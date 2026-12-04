// Mercedes Command Center | Interface grafica independente em SFML 3.
// As operacoes utilizam as classes do mesmo nucleo executado pelo CLI.
#include "Campeonato.hpp"
#include "EvolucaoMercedes.hpp"
#include "InteligenciaEstrategica.hpp"
#include "MoralEquipe.hpp"
#include "Persistencia.hpp"
#include "RelatorioGerencial.hpp"
#include "SimuladorDesempenho.hpp"
#include "funcionario.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
// Resolucao fisica da janela.
constexpr unsigned WINDOW_WIDTH = 1280u;
constexpr unsigned WINDOW_HEIGHT = 800u;

// Resolucao logica do layout original, mantida para preservar as proporcoes.
constexpr float W = 1920.f;
constexpr float H = 1080.f;
constexpr float PI = 3.14159265358979323846f;
const sf::Color BLACK(8, 13, 19);
const sf::Color BORDER(49, 72, 82);
const sf::Color TEAL(0, 232, 207);
const sf::Color SOFT(165, 189, 195);
const sf::Color WHITE(242, 249, 248);
const sf::Color GOLD(230, 192, 104);

std::string money(double value) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(0) << std::fabs(value);
    std::string s = ss.str();
    for (std::size_t i = s.size(); i > 3; i -= 3) s.insert(i-3, ".");
    return (value < 0 ? "-R$ " : "R$ ") + s;
}
std::string fixed(double value, int decimals = 1) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    return ss.str();
}
std::string shortText(const std::string& s, std::size_t n) {
    return s.size() > n && n > 3 ? s.substr(0, n - 3) + "..." : s;
}
std::string slug(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 'a' - 'A');
        if (c == ' ' || c == '-') c = '_';
    }
    return s;
}
std::string climate(int code) {
    return code == 1 ? "ENSOLARADO" : code == 2 ? "NUBLADO" : code == 3 ? "CHUVA" : "INDEFINIDO";
}

enum class Page {
    Home, Calendar, Race, Garage, Drivers, Team, Finance, Standings,
    Statistics, Market, Reports, Count
};
enum class Dialog { None, Load, Quit };
enum class Phase { Idle, Out, In };

struct Action {
    sf::FloatRect area;
    std::function<void()> execute;
};
struct Input {
    std::string label;
    std::string value;
    std::size_t limit;
};

class GUI {
public:
    GUI()
        : window_(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
                  "Mercedes-AMG Petronas | Command Center",
                  sf::Style::Titlebar | sf::Style::Close),
          championship_(2026) {
        window_.setFramerateLimit(60);

        // O layout virtual 16:9 ocupa 1280x720 pixels na janela 1280x800.
        // Margens verticais de 40 pixels impedem distorcao e cortes.
        sf::View interfaceView(sf::FloatRect({0.f, 0.f}, {W, H}));
        constexpr float viewportHeight = 720.f / static_cast<float>(WINDOW_HEIGHT);
        constexpr float viewportTop = (1.f - viewportHeight) / 2.f;
        interfaceView.setViewport(sf::FloatRect({0.f, viewportTop}, {1.f, viewportHeight}));
        window_.setView(interfaceView);

        championship_.carregarDadosPredefinidos();
        morale_ = std::make_unique<MoralEquipe>(championship_);
        inputs_ = {{{"NOME COMPLETO", "", 36}, {"IDADE", "25", 2},
                    {"SALARIO MENSAL", "12000", 10}, {"HABILIDADE", "85", 3}}};
        loadAssets();
        collectStaffIds();
    }

    void run() {
        sf::Clock clock;
        while (window_.isOpen()) {
            while (auto event = window_.pollEvent()) {
                if (event->is<sf::Event::Closed>()) dialog_ = Dialog::Quit;
                else if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (dialog_ != Dialog::None) dialog_ = Dialog::None;
                        else changePage(Page::Home);
                    } else if (key->code == sf::Keyboard::Key::F5) save();
                    else if (key->code == sf::Keyboard::Key::F9) dialog_ = Dialog::Load;
                    else if (key->code == sf::Keyboard::Key::Backspace && focus_ >= 0) {
                        auto& v = inputs_[static_cast<std::size_t>(focus_)].value;
                        if (!v.empty()) v.pop_back();
                    }
                } else if (auto* typed = event->getIf<sf::Event::TextEntered>()) {
                    if (focus_ >= 0 && page_ == Page::Market && dialog_ == Dialog::None) {
                        auto& input = inputs_[static_cast<std::size_t>(focus_)];
                        const auto c = typed->unicode;
                        if (c >= 32 && c <= 126 && input.value.size() < input.limit &&
                            (focus_ == 0 || (c >= '0' && c <= '9'))) {
                            input.value.push_back(static_cast<char>(c));
                        }
                    }
                } else if (auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button != sf::Mouse::Button::Left || phase_ != Phase::Idle) continue;
                    const auto p = window_.mapPixelToCoords(click->position);
                    if (dialog_ != Dialog::None &&
                        !sf::FloatRect({625.f, 337.f}, {670.f, 396.f}).contains(p)) continue;
                    bool handled = false;
                    for (auto it = actions_.rbegin(); it != actions_.rend(); ++it) {
                        if (it->area.contains(p)) { it->execute(); handled = true; break; }
                    }
                    if (!handled && page_ == Page::Market) focus_ = -1;
                }
            }
            update(clock.restart().asSeconds());
            render();
        }
    }

private:
    sf::RenderWindow window_;
    sf::Font body_;
    sf::Font heading_;
    bool customHeading_ = false;
    sf::Texture backdrop_;
    std::array<sf::Texture, 2> portraits_;
    std::array<bool, 2> portraitsOk_{};
    bool backdropOk_ = false;
    std::map<std::string, std::unique_ptr<sf::Texture>> emblems_;
    std::map<std::string, std::unique_ptr<sf::Texture>> flags_;
    sf::Texture track_;
    bool trackOk_ = false;
    Campeonato championship_;
    SimuladorDesempenho simulator_;
    EvolucaoMercedes evolution_;
    std::unique_ptr<MoralEquipe> morale_;
    Page page_ = Page::Home;
    Page next_ = Page::Home;
    Dialog dialog_ = Dialog::None;
    Phase phase_ = Phase::Idle;
    float transition_ = 0.f;
    float elapsed_ = 0.f;
    std::vector<Action> actions_;
    std::array<sf::Texture, 11> navIcons_;
    std::array<bool, 11> navIconsOk_{};
    std::array<Input, 4> inputs_;
    int focus_ = -1;
    int role_ = 0;
    bool reserveDriver_ = false;
    int nextId_ = 1;
    std::vector<std::string> staffIds_;
    std::size_t driverIndex_ = 0;
    int calendarPage_ = 0;
    int reportTab_ = 0;
    int tireStart_ = 1;
    int tireEnd_ = 2;
    int pitLap_ = 10;
    std::string status_ = "SISTEMA PRONTO  /  MERCEDES COMMAND CENTER ONLINE";

    bool openFont(sf::Font& font, const std::vector<std::string>& paths) {
        for (const auto& path : paths) if (font.openFromFile(path)) return true;
        return false;
    }
    void loadAssets() {
        if (!openFont(body_, {"assets/fonts/SpaceGrotesk-Regular.ttf",
             "assets/fonts/SpaceGrotesk-VariableFont_wght.ttf",
             "assets/fonts/BarlowCondensed-Regular.ttf",
             "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
             "C:/Windows/Fonts/arial.ttf"})) {
            throw std::runtime_error("Fonte base nao encontrada. Leia README_GUI.md.");
        }
        customHeading_ = openFont(heading_, {
            "assets/fonts/KinnHeavy.ttf", "assets/fonts/KinnHeavy.otf",
            "assets/fonts/Kinn-Heavy.otf", "assets/fonts/BarlowCondensed-Bold.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "C:/Windows/Fonts/arialbd.ttf"});
        backdropOk_ = backdrop_.loadFromFile("assets/backgrounds/command_center.jpg");
        portraitsOk_[0] = portraits_[0].loadFromFile("assets/images/pilotos/russell.png");
        portraitsOk_[1] = portraits_[1].loadFromFile("assets/images/pilotos/antonelli.png");
        trackOk_ = track_.loadFromFile("assets/images/track_decorative.png");
        const std::array<std::string, 11> names = {"Mercedes","McLaren","Ferrari","Red Bull",
            "Aston Martin","Alpine","Williams","Haas","Racing Bulls","Audi","Cadillac"};
        for (const auto& name : names) {
            auto texture = std::make_unique<sf::Texture>();
            if (texture->loadFromFile("assets/teams/" + slug(name) + ".png"))
                emblems_.emplace(name, std::move(texture));
        }
        const std::array<const char*, 11> menuIcons={
            "home", "calendar", "race", "garage", "drivers", "team", "finance",
            "standings", "statistics", "market", "reports"
        };
        for(std::size_t i=0;i<menuIcons.size();++i)
            navIconsOk_[i]=navIcons_[i].loadFromFile(
                std::string("assets/icons/nav/")+menuIcons[i]+".png");
        for (std::size_t i = 0; i < championship_.quantidadeEtapas(); ++i) {
            const auto country = championship_.getCorrida(i).getCircuito().getPais();
            if (flags_.count(country)) continue;
            std::string path = country;
            for (char& c : path) if (c == ' ') c = '_';
            auto texture = std::make_unique<sf::Texture>();
            if (texture->loadFromFile("assets/flags/" + path + ".png"))
                flags_.emplace(country, std::move(texture));
        }
    }

    void collectStaffIds() {
        staffIds_.clear();
        // Os identificadores sao recuperados da equipe apos carregar um save.
        for (int i = 1; i <= 5000; ++i) {
            auto id = "F" + std::to_string(i);
            if (championship_.getMercedes().buscarFuncionario(id)) staffIds_.push_back(id);
        }
        nextId_ = 1;
        while (championship_.getMercedes().buscarFuncionario("F" + std::to_string(nextId_))) ++nextId_;
    }
    void changePage(Page p) {
        if (p == page_ || phase_ != Phase::Idle || dialog_ != Dialog::None) return;
        next_ = p; phase_ = Phase::Out; transition_ = 0.f; focus_ = -1;
    }
    void update(float dt) {
        const float delta = std::clamp(dt, 0.f, .08f);
        elapsed_ += delta;
        transition_ += delta;
        if (phase_ == Phase::Out && transition_ >= .16f) {
            page_ = next_; phase_ = Phase::In; transition_ = 0.f;
        } else if (phase_ == Phase::In && transition_ >= .28f) {
            phase_ = Phase::Idle; transition_ = 0.f;
        }
    }
    void box(float x,float y,float w,float h,sf::Color c) {
        sf::RectangleShape r({w,h});r.setPosition({x,y});r.setFillColor(c);window_.draw(r);
    }
    void line(float x,float y,float xx,float yy,float width,sf::Color c) {
        const float dx=xx-x,dy=yy-y;
        sf::RectangleShape s({std::hypot(dx,dy),width});
        s.setPosition({x,y});s.setRotation(sf::degrees(std::atan2(dy,dx)*180.f/PI));
        s.setFillColor(c);window_.draw(s);
    }
    void disc(float x,float y,float radius,sf::Color color) {
        sf::CircleShape s(radius);s.setPosition({x-radius,y-radius});
        s.setFillColor(color);window_.draw(s);
    }
    void label(const std::string& s,float x,float y,unsigned size=19,
               sf::Color c=WHITE,bool heavy=false) {
        const sf::Font& font=heavy && customHeading_ ? heading_ : body_;
        sf::Text t(font,s,size);t.setFillColor(c);t.setPosition({x,y});
        if (heavy && !customHeading_) t.setStyle(sf::Text::Bold);
        window_.draw(t);
    }
    void imageFit(const sf::Texture& tex,float x,float y,float w,float h,
                  sf::Color tint=sf::Color::White) {
        const auto z=tex.getSize();if (!z.x || !z.y) return;
        const float scale=std::min(w/z.x,h/z.y);
        sf::Sprite s(tex);s.setScale({scale,scale});
        s.setPosition({x+(w-z.x*scale)/2.f,y+(h-z.y*scale)/2.f});
        s.setColor(tint);window_.draw(s);
    }
    void imageCover(const sf::Texture& tex,float x,float y,float w,float h,
                    sf::Color tint=sf::Color::White) {
        const auto z=tex.getSize();if (!z.x || !z.y) return;
        int tw=static_cast<int>(z.x),th=static_cast<int>(z.y);
        const float ratio=w/h;
        if (static_cast<float>(tw)/th>ratio) tw=static_cast<int>(th*ratio);
        else th=static_cast<int>(tw/ratio);
        tw=std::max(1,tw);th=std::max(1,th);
        sf::Sprite s(tex);s.setTextureRect(sf::IntRect({(static_cast<int>(z.x)-tw)/2,
            (static_cast<int>(z.y)-th)/2},{tw,th}));
        s.setScale({w/tw,h/th});s.setPosition({x,y});s.setColor(tint);
        window_.draw(s);
    }
    void badge(const std::string& team,float x,float y,float size) {
        const auto it=emblems_.find(team);
        if (it!=emblems_.end()) imageFit(*it->second,x,y,size,size);
        else { disc(x+size/2,y+size/2,size/2,sf::Color(18,85,85));
               label(team.substr(0,std::min<std::size_t>(2,team.size())),x+size/5,y+size/4,19,WHITE,true); }
    }
    void flag(const std::string& country,float x,float y,float size) {
        const auto it=flags_.find(country);
        if (it!=flags_.end()) imageFit(*it->second,x,y,size,size);
        else { disc(x+size/2,y+size/2,size/2,sf::Color(15,109,99));
               label(country.substr(0,2),x+size/5,y+size/4,16,WHITE,true); }
    }
    void progress(float x,float y,float w,float ratio,sf::Color color=TEAL) {
        box(x,y,w,8,sf::Color(48,66,76));
        box(x,y,w*std::clamp(ratio,0.f,1.f),8,color);
    }
    void button(const std::string& title,float x,float y,float w,float h,
                std::function<void()> callback,bool primary=false,bool enabled=true) {
        const sf::FloatRect rect({x,y},{w,h});
        const auto mouse=window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
        const bool hover=enabled&&rect.contains(mouse);
        sf::Color background=primary?sf::Color(0,143,126):sf::Color(30,49,57);
        if(hover)background=primary?sf::Color(0,195,174):sf::Color(45,71,77);
        if(!enabled)background=sf::Color(27,39,44);
        rounded(x,y,w,h,8,background);
        if(primary)rounded(x,y,4,h,2,TEAL);
        const std::string labelText=shortText(title,static_cast<std::size_t>(w/10.8f));
        label(labelText,x+17,y+(h-22.f)/2.f,16,enabled?WHITE:SOFT,primary);
        if(enabled)actions_.push_back({rect,std::move(callback)});
    }
    void softText(const std::string& str,float x,float y,unsigned sz=17) {
        label(str,x,y,sz,SOFT);
    }
    void title(const std::string& heading,const std::string& subtitle) {
        label(heading,42,141,42,WHITE,true);
        softText(subtitle,46,200,17);
        box(42,237,W-84,1,BORDER);box(42,237,155,2,TEAL);
    }
    std::string currentDate() const {
        if (const Corrida* gp=championship_.getCorridaAtual()) return gp->getData();
        if (championship_.quantidadeEtapas())
            return championship_.getCorrida(championship_.quantidadeEtapas()-1).getData();
        return "2026-01-01";
    }
    void action(const std::function<void()>& work) {
        try {work();} catch(const std::exception& e) {status_=std::string("ERRO: ")+e.what();}
    }
    void simulate() {
        action([this] {
            const Corrida* gp=championship_.getCorridaAtual();
            if (!gp) {status_="TEMPORADA CONCLUIDA";return;}
            if (gp->getEstado()!=EstadoCorrida::NAO_INICIADA) {
                status_="ESTE GP JA FOI SIMULADO; AVANCE A ETAPA";return;
            }
            morale_->sincronizar(championship_);
            championship_.simularEtapa(simulator_,morale_.get());
            morale_->registrarResultado(championship_,championship_.getCorrida(championship_.getEtapaAtual()));
            evolution_.registrar(championship_);
            status_="GP SIMULADO - RESULTADOS E GRAFICOS ATUALIZADOS";
            changePage(Page::Race);
        });
    }
    void advance() {
        action([this] {
            championship_.avancarEtapa();
            status_=championship_.temporadaFinalizada()?"TEMPORADA FINALIZADA":"PROXIMA ETAPA LIBERADA";
        });
    }
    void improve(const std::string& component,double cost) {
        action([this,component,cost] {
            auto pilots=championship_.getMercedes().listarPilotos();
            if (driverIndex_>=pilots.size()) return;
            const std::string id=pilots[driverIndex_]->getId();
            const bool success=championship_.getMercedes().melhorarCarro(
                id,component,2.0,cost,currentDate());
            if(success) morale_->registrarMelhoria(id);
            status_=success?"PECA MELHORADA; CAIXA ATUALIZADO":"MELHORIA RECUSADA PELO GERENCIAMENTO";
        });
    }
    void maintain() {
        action([this] {
            auto pilots=championship_.getMercedes().listarPilotos();
            if(driverIndex_>=pilots.size()) return;
            const std::string id=pilots[driverIndex_]->getId();
            const bool success=championship_.getMercedes().realizarManutencao(
                id,10.,100000.,currentDate());
            if(success) morale_->registrarMelhoria(id);
            status_=success?"MANUTENCAO CONCLUIDA":"MANUTENCAO INDISPONIVEL";
        });
    }
    void pay() {
        action([this] {
            const bool success=championship_.getMercedes().pagarFolhaMensal(currentDate().substr(0,7));
            if(success) morale_->registrarPagamentoSalarios();
            status_=success?"FOLHA SALARIAL PAGA":"FOLHA JA PAGA OU CAIXA INSUFICIENTE";
        });
    }
    void meeting() {
        action([this] {
            morale_->sincronizar(championship_);
            status_=morale_->realizarReuniao(championship_)
                ?"REUNIAO CONCLUIDA, MORAL ATUALIZADA":"REUNIAO INDISPONIVEL NESTA ETAPA";
        });
    }
    void tires() {
        action([this] {
            const Corrida* gp=championship_.getCorridaAtual();
            auto pilots=championship_.getMercedes().listarPilotos();
            if(!gp || gp->getEstado()!=EstadoCorrida::NAO_INICIADA || driverIndex_>=pilots.size()) {
                status_="NAO HA GP PENDENTE";return;
            }
            if(gp->getClima()!=3 && (tireStart_>3 || tireEnd_>3 || tireStart_==tireEnd_)) {
                status_="EM PISTA SECA, USE DOIS COMPOSTOS SECOS DISTINTOS";return;
            }
            const int lap=std::clamp(pitLap_,1,std::max(1,gp->getQtdVoltas()-1));
            simulator_.definirEstrategia(pilots[driverIndex_]->getId(),
                {static_cast<CompostoPneu>(tireStart_),static_cast<CompostoPneu>(tireEnd_),lap});
            status_="ESTRATEGIA DE PNEUS APLICADA AO PROXIMO GP";
        });
    }
    void save() {
        action([this] {
            Persistencia::salvar(championship_,simulator_);
            evolution_.salvar(championship_);
            morale_->salvar(championship_);
            status_="CAMPEONATO E MODULOS SALVOS";
        });
    }
    void load() {
        action([this] {
            Persistencia::carregar(championship_,simulator_);
            evolution_=EvolucaoMercedes{};
            try {evolution_.carregar(championship_);} catch(const std::exception&) {evolution_=EvolucaoMercedes{};}
            morale_=std::make_unique<MoralEquipe>(championship_);
            try {morale_->carregar(championship_);} catch(const std::exception&) {
                morale_=std::make_unique<MoralEquipe>(championship_);
            }
            collectStaffIds();driverIndex_=0;calendarPage_=0;
            status_="SAVE RESTAURADO";
        });
    }
    void hire() {
        action([this] {
            const std::string name=inputs_[0].value;
            if(name.find_first_not_of(' ')==std::string::npos) {
                status_="DIGITE O NOME DO PROFISSIONAL";return;
            }
            const int age=std::stoi(inputs_[1].value);
            const double salary=std::stod(inputs_[2].value);
            const int skill=std::stoi(inputs_[3].value);
            if(age<18||age>100||salary<1000||salary>1000000||skill<0||skill>100) {
                status_="IDADE 18-100, SALARIO 1000-1000000, HABILIDADE 0-100";return;
            }
            if(reserveDriver_) {
                // Reserva cadastrado de verdade no elenco. Corridas ja criadas nao o inscrevem.
                auto& team=championship_.getMercedes();
                auto pilots=team.listarPilotos();
                if(pilots.empty()){status_="SEM CARRO DE REFERENCIA";return;}
                int suffix=90;
                while(team.buscarPiloto("R"+std::to_string(suffix))) ++suffix;
                team.cadastrarPiloto(Piloto(name,"R"+std::to_string(suffix),age,
                    pilots.front()->getCarro(),12,salary,0.,skill,skill));
                morale_->sincronizar(championship_);
                status_="PILOTO RESERVA CADASTRADO; NAO INSCRITO NOS GPS EXISTENTES";
            } else {
                auto& team=championship_.getMercedes();
                while(team.buscarFuncionario("F"+std::to_string(nextId_))) ++nextId_;
                const std::string id="F"+std::to_string(nextId_++);
                const Contrato contract(12,salary,0.);
                std::unique_ptr<Funcionario> person;
                if(role_==0) person=std::make_unique<Engenheiro>(name,id,age,contract,0,"Aerodinamica");
                else if(role_==1) person=std::make_unique<Mecanico>(name,id,age,contract,0,skill);
                else if(role_==2) person=std::make_unique<Estrategista>(name,id,age,contract,0,skill/2);
                else person=std::make_unique<ChefeEquipe>(name,id,age,contract,0,skill/2);
                team.cadastrarFuncionario(std::move(person));
                staffIds_.push_back(id);
                morale_->registrarContratacao(championship_);
                status_="FUNCIONARIO CONTRATADO - "+name+" ("+id+")";
            }
            inputs_[0].value.clear();focus_=-1;
        });
    }
    void exportReport(int type) {
        action([this,type] {
            std::string content;
            if(type==0) content=RelatorioGerencial::gerar(championship_);
            else if(type==1) content=evolution_.relatorio();
            else content=InteligenciaEstrategica::gerar(championship_,simulator_);
            std::filesystem::create_directories("data/relatorios");
            const std::string suffix=type==0?"gerencial":type==1?"evolucao":"estrategia";
            const std::string path="data/relatorios/"+suffix+"_"+std::to_string(championship_.getTemporada())+".txt";
            std::ofstream out(path);
            if(!out||!(out<<content)) throw std::runtime_error("Falha na exportacao do TXT");
            status_="RELATORIO EXPORTADO: "+path;
        });
    }
    void applyRecommendation() {
        action([this] {
            const auto suggestions=InteligenciaEstrategica::recomendar(championship_,simulator_);
            if(suggestions.empty()) {status_="SEM INVESTIMENTOS RECOMENDADOS";return;}
            const bool success=InteligenciaEstrategica::aplicar(championship_,simulator_,0u);
            if(success) morale_->registrarMelhoria(suggestions.front().idPiloto);
            status_=success?"INVESTIMENTO RECOMENDADO APLICADO":"INVESTIMENTO NAO REALIZADO";
        });
    }

    void tinyTrack(float x,float y,float w,float h,sf::Color color=TEAL) {
        const std::array<sf::Vector2f,12> pts={{{.18f,.18f},{.57f,.12f},{.86f,.28f},
            {.81f,.49f},{.66f,.46f},{.61f,.78f},{.40f,.84f},{.21f,.68f},
            {.34f,.53f},{.14f,.47f},{.10f,.29f},{.18f,.18f}}};
        for(int pass=0;pass<2;++pass) {
            for(std::size_t i=1;i<pts.size();++i)
                line(x+pts[i-1].x*w,y+pts[i-1].y*h,x+pts[i].x*w,y+pts[i].y*h,
                     pass==0?9.f:3.2f,pass==0?sf::Color(14,53,56):color);
        }
    }
    void rounded(float x,float y,float w,float h,float r,sf::Color col) {
        const float rr=std::min({r,w/2.f,h/2.f});
        sf::ConvexShape poly;
        poly.setPointCount(24);
        std::size_t idx=0;
        for(int q=0;q<4;++q) {
            const float cx=(q<2)?x+w-rr:x+rr;
            const float cy=(q==0||q==1)?y+rr:y+h-rr;
            const float start=static_cast<float>(q)*90.f-90.f;
            for(int k=0;k<6;++k) {
                const float a=(start+static_cast<float>(k)*18.f)*PI/180.f;
                poly.setPoint(idx++,{cx+rr*std::cos(a),cy+rr*std::sin(a)});
            }
        }
        poly.setFillColor(col);window_.draw(poly);
    }
    void card(float x,float y,float w,float h,sf::Color fill=sf::Color(18,30,37)) {
        rounded(x+1,y+7,w,h,13,sf::Color(0,0,0,52));
        rounded(x,y,w,h,12,BORDER);
        rounded(x+1,y+1,w-2,h-2,11,fill);
    }
    void tinyLabel(const std::string& str,float x,float y) {label(str,x,y,13,SOFT,true);}
    void chrome() {
        // A trama discreta evita um fundo completamente vazio sem competir com o conteudo.
        for(int i=0;i<13;++i)line(308.f+150.f*i,110.f,308.f+150.f*i,1013.f,1.f,sf::Color(24,45,51,34));
        for(int i=0;i<7;++i)line(303.f,136.f+i*148.f,1900.f,136.f+i*148.f,1.f,sf::Color(24,45,51,30));
        box(291,94,1,986,sf::Color(43,69,73));
    }
    void showIcon(std::size_t i,float x,float y,float side,sf::Color tint) {
        if (i>=navIcons_.size()||!navIconsOk_[i]) {
            if(i==2)tinyTrack(x,y,side,side,tint);
            else disc(x+side/2,y+side/2,side/3,tint);
            return;
        }
        const auto& t=navIcons_[i];sf::Sprite sprite(t);
        const auto dim=t.getSize();
        if(!dim.x||!dim.y)return;
        const float scale=side/static_cast<float>(std::max(dim.x,dim.y));
        sprite.setScale({scale,scale});sprite.setPosition({x,y});sprite.setColor(tint);
        window_.draw(sprite);
    }
    void sidebar() {
        box(0,0,290,H,sf::Color(8,18,24));
        box(289,0,1,H,BORDER);
        // Monograma vetorial do projeto (nao copia o simbolo de um fabricante).
        disc(54,52,23,sf::Color(20,65,66));
        line(38,63,54,34,2.6f,WHITE);line(54,34,72,63,2.6f,WHITE);line(38,63,72,63,2.6f,WHITE);
        label("MERCEDES",92,16,25,WHITE,true);
        label("PETRONAS / F1 MANAGER",93,54,12,TEAL,true);
        line(26,99,262,99,1.f,BORDER);
        tinyLabel("NAVEGACAO / CENTRAL",30,122);
        const std::array<const char*,11> names={
            "Dashboard","Calendario","Central de corridas","Desenvolvimento","Pilotos",
            "Equipe & moral","Financeiro","Classificacao","Estatisticas","Mercado","Relatorios"
        };
        for(std::size_t i=0;i<names.size();++i) {
            const float y=158.f+static_cast<float>(i)*65.f;
            const bool active=static_cast<std::size_t>(page_)==i;
            const sf::FloatRect rect({13.f,y},{264.f,55.f});
            const auto m=window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
            const bool hover=rect.contains(m);
            if(active||hover)rounded(12,y,265,55,9,active?sf::Color(13,67,65):sf::Color(22,39,46));
            if(active)rounded(12,y,4,55,2,TEAL);
            showIcon(i,30,y+12,30,active?TEAL:sf::Color(173,197,198));
            label(names[i],78,y+14,18,active?WHITE:SOFT,active);
            if(i!=2)label(i<9?"0"+std::to_string(i+1):std::to_string(i+1),245,y+17,12,active?TEAL:sf::Color(77,108,112));
            actions_.push_back({rect,[this,i]{changePage(static_cast<Page>(i));}});
        }
        box(28,888,233,1,BORDER);
        label("///AMG",29,914,33,TEAL,true);
        softText("BRACKLEY / REINO UNIDO",29,966,14);
        softText("INF112  /  CARREIRA 2026",29,988,13);
        tinyLabel("SIMULADOR DE GERENCIAMENTO",30,1033);
    }
    void header() {
        box(291,0,W-291,103,sf::Color(8,17,23,246));
        line(291,102,W,102,1.f,BORDER);
        tinyLabel("MERCEDES-AMG PETRONAS",328,15);
        label("TEAM COMMAND CENTER",326,37,31,WHITE,true);
        rounded(1055,28,170,44,9,sf::Color(18,45,49));
        disc(1073,50,5,TEAL);
        label("CARREIRA 2026",1085,40,16,WHITE,true);
        rounded(1245,23,343,55,10,sf::Color(17,31,38));
        tinyLabel("CAIXA DISPONIVEL",1263,29);
        label(money(championship_.getMercedes().getFinanceiro().getSaldo()),1263,45,22,TEAL,true);
        button("SALVAR",1611,26,127,48,[this]{save();},true);
        button("CARREGAR",1754,26,130,48,[this]{dialog_=Dialog::Load;});
    }
    void footer() {
        box(291,1020,1629,60,sf::Color(8,17,23,250));
        line(291,1020,W,1020,1.f,BORDER);
        disc(330,1050,5,TEAL);
        label(shortText(status_,130),349,1036,16,SOFT);
        label("F5  SALVAR   |   F9  CARREGAR   |   ESC  HOME",1480,1037,13,SOFT);
    }
    void pageHeading(const std::string& eyebrow,const std::string& name,const std::string& detail) {
        label(eyebrow,324,132,15,TEAL,true);
        label(name,320,165,45,WHITE,true);
        softText(detail,326,227,17);
        line(321,260,1879,260,1.f,BORDER);
        line(321,260,150+321,260,3.f,TEAL);
    }
    void photoPanel(std::size_t index,float x,float y,float w,float h) {
        if(index<2&&portraitsOk_[index])imageCover(portraits_[index],x,y,w,h);
        else {rounded(x,y,w,h,10,sf::Color(0,64,59));label("PILOTO",x+20,y+h/2,18,WHITE,true);}
    }
    void driverTile(const Piloto& p,std::size_t index,float x,float y) {
        card(x,y,480,346,sf::Color(13,31,38));
        photoPanel(index,x+234,y+4,241,338);
        box(x+222,y+4,9,338,sf::Color(9,31,37,190));
        tinyLabel(index==0?"PILOTO / CARRO 01":"PILOTO / CARRO 02",x+22,y+22);
        const std::string n=p.getNome();
        const auto sep=n.find_last_of(' ');
        label(shortText(sep==std::string::npos?n:n.substr(0,sep),18),x+22,y+73,28,WHITE,true);
        label(shortText(sep==std::string::npos?"":n.substr(sep+1),12),x+22,y+112,34,TEAL,true);
        label(std::to_string(p.getPontos())+" PTS",x+25,y+191,29,WHITE,true);
        tinyLabel("PONTOS NA TEMPORADA",x+24,y+234);
        progress(x+22,y+271,186,static_cast<float>(p.getCarro().getCondicao()/100.),TEAL);
        tinyLabel("CONDICAO DO CARRO",x+24,y+289);
    }
    void home() {
        label("CARREIRA  /  TEMPORADA 2026",326,131,15,TEAL,true);
        label("SEU LEGADO COMECA AQUI",320,160,48,WHITE,true);
        softText("Gestao estrategica, corrida a corrida. Cada decisao muda a temporada.",327,221,18);
        const auto pilots=championship_.getMercedes().listarPilotos();
        const auto ranking=championship_.calcularClassificacao();
        int rank=1;
        for(const auto& r:ranking.equipes){if(r.equipe==championship_.getMercedes().getNome())break;++rank;}
        // Cartao principal com identidade Mercedes e fotografia em destaque.
        card(321,272,980,328,sf::Color(11,37,43));
        if(backdropOk_)imageCover(backdrop_,323,274,976,324,sf::Color(255,255,255,125));
        if(portraitsOk_[0])photoPanel(0,928,275,369,322);
        box(323,274,609,324,sf::Color(9,29,34,235));
        rounded(323,274,6,324,3,TEAL);
        label("MERCEDES",352,291,50,WHITE,true);
        label("AMG PETRONAS",354,351,35,TEAL,true);
        tinyLabel("RACE MANAGEMENT / TEAM PRINCIPAL",357,417);
        line(357,460,842,460,1.f,BORDER);
        label("P"+std::to_string(rank),358,481,38,WHITE,true);
        tinyLabel("CONSTRUTORES",425,497);
        label(std::to_string(championship_.getEtapaAtual()+1)+"/"+
             std::to_string(championship_.quantidadeEtapas()),610,486,26,TEAL,true);
        tinyLabel("ETAPA ATUAL",685,497);
        button("CENTRAL DE CORRIDA",352,544,292,42,[this]{changePage(Page::Race);},true);
        // Card do GP
        card(1321,272,558,328,sf::Color(16,37,44));
        tinyLabel("PROXIMA ETAPA / RACE WEEK",1348,289);
        if(const Corrida* gp=championship_.getCorridaAtual()) {
            auto c=gp->getCircuito();
            flag(c.getPais(),1813,284,48);
            label(shortText(c.getNome(),22),1345,329,30,WHITE,true);
            softText(c.getPais()+"  /  "+gp->getData(),1348,373,17);
            tinyTrack(1419,423,355,124,sf::Color(81,218,201));
            button("SIMULAR GP",1348,554,237,40,[this]{simulate();},true);
            button("AVANCAR",1598,554,247,40,[this]{advance();});
        }else {label("TEMPORADA ENCERRADA",1350,350,27,WHITE,true);}
        // Cartoes dos titulares
        if(!pilots.empty())driverTile(*pilots[0],0,321,625);
        if(pilots.size()>1)driverTile(*pilots[1],1,817,625);
        // Tabela resumida com emblemas de equipes
        card(1321,625,558,346,sf::Color(15,30,38));
        label("MUNDIAL DE CONSTRUTORES",1343,649,21,WHITE,true);
        tinyLabel("CLASSIFICACAO AO VIVO",1345,688);
        for(std::size_t i=0;i<6&&i<ranking.equipes.size();++i) {
            const auto& r=ranking.equipes[i];const float y=714.f+static_cast<float>(i)*39.f;
            if(r.equipe=="Mercedes")rounded(1333,y,536,37,6,sf::Color(18,79,74));
            label(std::to_string(i+1),1349,y+6,16,SOFT,true);
            badge(r.equipe,1383,y+2,30);
            label(shortText(r.equipe,19),1427,y+7,16,WHITE,true);
            label(std::to_string(r.pontos)+" pts",1758,y+7,16,r.equipe=="Mercedes"?TEAL:SOFT,true);
        }
    }
    void calendar() {
        pageHeading("TEMPORADA / ORGANIZACAO", "CALENDARIO DE GRANDES PREMIOS", "Todas as etapas do campeonato com pais, data e situacao.");
        const int pageCount=static_cast<int>((championship_.quantidadeEtapas()+11)/12);
        calendarPage_=std::clamp(calendarPage_,0,std::max(0,pageCount-1));
        for(int i=0;i<12;++i) {
            const std::size_t idx=static_cast<std::size_t>(calendarPage_*12+i);
            if(idx>=championship_.quantidadeEtapas())break;
            const Corrida& gp=championship_.getCorrida(idx);auto c=gp.getCircuito();
            const int col=i%3,row=i/3;
            const float x=319.f+static_cast<float>(col)*527.f;
            const float y=293.f+static_cast<float>(row)*165.f;
            card(x,y,507,148,sf::Color(16,32,40));
            if(idx==championship_.getEtapaAtual())rounded(x,y,5,148,3,TEAL);
            tinyLabel("ROUND "+std::to_string(idx+1),x+20,y+11);
            flag(c.getPais(),x+427,y+12,49);
            label(shortText(c.getNome(),25),x+20,y+47,22,WHITE,true);
            softText(shortText(c.getPais(),23),x+20,y+92,16);
            label(gp.getEstado()==EstadoCorrida::FINALIZADA?"CONCLUIDO":"PENDENTE",x+321,y+104,13,
                gp.getEstado()==EstadoCorrida::FINALIZADA?TEAL:SOFT,true);
        }
        button("ANTERIOR",1469,976,180,34,[this]{calendarPage_=std::max(0,calendarPage_-1);},false,calendarPage_>0);
        label("PAGINA "+std::to_string(calendarPage_+1)+" / "+std::to_string(pageCount),1667,983,13,SOFT);
        button("PROXIMA",1767,976,112,34,[this,pageCount]{calendarPage_=std::min(pageCount-1,calendarPage_+1);},true,calendarPage_+1<pageCount);
    }
    void race() {
        pageHeading("CENTRO ESPORTIVO / BOX", "CENTRAL DE CORRIDAS", "Prepare compostos, escolha a parada e simule o proximo GP.");
        const Corrida* gp=championship_.getCorridaAtual();
        if(!gp){card(319,287,1558,664);label("TEMPORADA ENCERRADA",360,329,39,WHITE,true);return;}
        auto c=gp->getCircuito();
        card(319,286,947,667,sf::Color(14,34,41));
        tinyLabel("GRANDE PREMIO / ETAPA "+std::to_string(championship_.getEtapaAtual()+1),352,314);
        flag(c.getPais(),1163,310,64);
        label(shortText(c.getNome(),35),346,356,42,WHITE,true);
        softText(c.getPais()+"  /  "+gp->getData()+"  /  "+climate(gp->getClima()),351,423,19);
        line(349,470,1213,470,1.f,BORDER);
        if(trackOk_)imageFit(track_,520,484,560,289,sf::Color(90,229,205));
        else tinyTrack(528,496,526,250,TEAL);
        label(std::to_string(gp->getQtdVoltas())+" VOLTAS",358,796,26,WHITE,true);
        button("SIMULAR ESTE GP",355,868,425,58,[this]{simulate();},true);
        button("AVANCAR ETAPA",800,868,421,58,[this]{advance();});
        card(1286,286,591,667,sf::Color(14,30,38));
        label("PLANO ESTRATEGICO",1312,314,25,TEAL,true);
        const auto pilots=championship_.getMercedes().listarPilotos();
        for(std::size_t i=0;i<2&&i<pilots.size();++i)
            button(shortText(pilots[i]->getNome(),20),1310+static_cast<float>(i)*276.f,372,260,50,
                   [this,i]{driverIndex_=i;},driverIndex_==i);
        const std::array<const char*,5> tireNames={"MACIO","MEDIO","DURO","INTERM.","CHUVA"};
        tinyLabel("COMPOSTO DE LARGADA",1312,462);
        for(int i=0;i<5;++i)button(tireNames[i],1311+static_cast<float>(i%3)*183.f,492+static_cast<float>(i/3)*52.f,
            173,42,[this,i]{tireStart_=i+1;},tireStart_==i+1);
        tinyLabel("COMPOSTO APOS O PIT STOP",1312,616);
        for(int i=0;i<5;++i)button(tireNames[i],1311+static_cast<float>(i%3)*183.f,644+static_cast<float>(i/3)*52.f,
            173,42,[this,i]{tireEnd_=i+1;},tireEnd_==i+1);
        tinyLabel("VOLTA DA PARADA",1312,758);
        button("-",1312,792,66,43,[this]{pitLap_=std::max(1,pitLap_-1);});
        label(std::to_string(pitLap_),1412,801,24,WHITE,true);
        button("+",1463,792,66,43,[this,gp]{pitLap_=std::min(gp->getQtdVoltas()-1,pitLap_+1);});
        button("APLICAR ESTRATEGIA",1312,875,535,48,[this]{tires();},true,
               gp->getEstado()==EstadoCorrida::NAO_INICIADA);
    }
    void garage() {
        pageHeading("FABRICA / DESENVOLVIMENTO", "GARAGEM MERCEDES", "Upgrade de pecas e manutencao vinculados ao saldo disponivel.");
        const auto pilots=championship_.getMercedes().listarPilotos();
        if(pilots.empty())return;
        driverIndex_=std::min(driverIndex_,pilots.size()-1);
        card(319,287,819,663,sf::Color(15,33,40));
        for(std::size_t i=0;i<2&&i<pilots.size();++i)button(shortText(pilots[i]->getNome(),23),345+static_cast<float>(i)*384.f,
            319,363,54,[this,i]{driverIndex_=i;},driverIndex_==i);
        const auto& p=*pilots[driverIndex_];const auto& car=p.getCarro();
        tinyLabel("MERCEDES / CARRO SELECIONADO",350,413);
        label(shortText(car.getModelo(),29),347,450,36,WHITE,true);
        tinyTrack(780,488,279,200,sf::Color(37,120,119));
        tinyLabel("CONDICAO",349,530);
        label(fixed(car.getCondicao(),0)+"%",349,560,47,WHITE,true);
        progress(352,631,668,static_cast<float>(car.getCondicao()/100.));
        tinyLabel("INDICE DE DESEMPENHO",349,671);
        label(fixed(car.calcularDesempenho(),1),349,703,50,TEAL,true);
        button("MANUTENCAO / R$ 100.000",349,861,761,64,[this]{maintain();},true);
        card(1156,287,723,663,sf::Color(16,32,40));
        label("LABORATORIO DE MELHORIAS",1185,316,25,TEAL,true);
        const std::array<const char*,4> names={"UNIDADE DE POTENCIA","SISTEMA DE FREIOS","SUSPENSAO","CHASSI"};
        const std::array<const char*,4> keys={"motor","freio","suspensao","chassi"};
        const std::array<double,4> price={500000.,250000.,300000.,400000.};
        for(int i=0;i<4;++i){
            const float y=391.f+static_cast<float>(i)*133.f;
            tinyLabel("COMPONENTE / NIVEL +2",1188,y);
            label(names[i],1188,y+34,23,WHITE,true);
            label(money(price[i]),1189,y+71,16,SOFT);
            button("INVESTIR",1624,y+21,220,57,[this,i,keys,price]{improve(keys[i],price[i]);},i==0);
            if(i<3)line(1187,y+110,1845,y+110,1.f,BORDER);
        }
    }
    void drivers() {
        pageHeading("RACE PERSONNEL / MERCEDES", "SALA DOS PILOTOS", "Escolha um titular e consulte seu desempenho na temporada.");
        const auto pilots=championship_.getMercedes().listarPilotos();if(pilots.empty())return;
        driverIndex_=std::min(driverIndex_,std::min<std::size_t>(pilots.size()-1,1));
        for(std::size_t i=0;i<2&&i<pilots.size();++i)button(shortText(pilots[i]->getNome(),24),321+static_cast<float>(i)*309.f,
            277,293,52,[this,i]{driverIndex_=i;},i==driverIndex_);
        const auto& p=*pilots[driverIndex_];
        card(320,347,1558,610,sf::Color(15,36,42));
        photoPanel(driverIndex_,1200,349,676,604);
        box(322,349,880,607,sf::Color(10,34,40,248));
        label("MERCEDES / PILOTO TITULAR",364,397,18,TEAL,true);
        const auto n=p.getNome();const auto sp=n.find_last_of(' ');
        label(shortText(sp==std::string::npos?n:n.substr(0,sp),15),361,469,66,WHITE,true);
        label(shortText(sp==std::string::npos?"":n.substr(sp+1),15),361,545,74,TEAL,true);
        label("#"+p.getId(),366,650,26,SOFT,true);
        const std::array<std::pair<std::string,std::string>,3> specs={{{"PONTOS",std::to_string(p.getPontos())},
            {"VITORIAS",std::to_string(p.getVitorias())},{"HABILIDADE",fixed(p.getHabilidade(),0)}}};
        for(std::size_t i=0;i<specs.size();++i){const float x=362+static_cast<float>(i)*270.f;
            label(specs[i].second,x,720,39,i==2?TEAL:WHITE,true);tinyLabel(specs[i].first,x,779);}
        tinyLabel("CONSISTENCIA",365,840);
        progress(369,872,748,static_cast<float>(p.getConsistencia()/100.));
        button("DEFINIR ESTRATEGIA",365,901,337,44,[this]{changePage(Page::Race);},true);
        if(pilots.size()>2)tinyLabel("RESERVAS: "+std::to_string(pilots.size()-2),1506,972);
    }
    void team() {
        pageHeading("PEOPLE / OPERATIONS", "GESTAO DE EQUIPE", "Moral, contratacoes e administracao dos funcionarios da Mercedes.");
        card(320,284,632,666,sf::Color(15,33,40));
        label("RECURSOS HUMANOS",350,317,26,TEAL,true);
        tinyLabel("FUNCIONARIOS CADASTRADOS",350,399);
        label(std::to_string(championship_.getMercedes().quantidadeFuncionarios()),350,427,57,WHITE,true);
        tinyLabel("FOLHA SALARIAL MENSAL",350,536);
        label(money(championship_.getMercedes().folhaSalarialMensal()),350,568,34,WHITE,true);
        button("PAGAR FOLHA",351,715,563,57,[this]{pay();},true);
        button("REUNIAO DE MOTIVACAO",351,789,563,57,[this]{meeting();});
        button("ABRIR MERCADO",351,861,563,57,[this]{changePage(Page::Market);});
        card(978,284,901,666,sf::Color(16,32,40));
        label("TERMOMETRO DO TIME",1011,317,26,TEAL,true);
        morale_->sincronizar(championship_);
        std::istringstream ss(morale_->relatorio(championship_));std::string s;int n=0;
        while(std::getline(ss,s)&&n<15){label(shortText(s,86),1012,390+n*34.f,18,WHITE);++n;}
    }
    void finance() {
        pageHeading("BUDGET / CONTROL", "CENTRO FINANCEIRO", "Caixa, despesas, receitas e investimento durante a temporada.");
        const auto& f=championship_.getMercedes().getFinanceiro();
        const std::array<std::pair<const char*,double>,4> values={{{"SALDO DISPONIVEL",f.getSaldo()},
            {"ORCAMENTO INICIAL",f.getOrcamento()},{"RECEITAS ACUMULADAS",f.getReceitasTotais()},
            {"DESPESAS ACUMULADAS",f.getDespesasTotais()}}};
        for(std::size_t i=0;i<4;++i){const float x=321.f+(i%2)*789.f,y=288.f+(i/2)*318.f;
            card(x,y,765,285,sf::Color(15,32,40));
            tinyLabel(values[i].first,x+32,y+31);
            label(money(values[i].second),x+31,y+86,39,i==3?GOLD:WHITE,true);
            progress(x+33,y+190,692,static_cast<float>(std::abs(values[i].second)/
                     std::max(1.,f.getOrcamento())),i==3?GOLD:TEAL);
            softText("ATUALIZADO PELO GERENCIAMENTO",x+35,y+220,15);
        }
        softText("TRANSACOES REGISTRADAS: "+std::to_string(f.quantidadeTransacoes()),333,957,17);
    }
    void standings() {
        pageHeading("CAMPEONATO / LIVE TABLE", "CLASSIFICACAO", "Emblemas de equipe, pontuacao e classificacao apos cada GP.");
        const auto rank=championship_.calcularClassificacao();
        card(321,287,765,674);card(1106,287,772,674);
        label("CONSTRUTORES",352,311,25,TEAL,true);
        label("PILOTOS",1135,311,25,TEAL,true);
        for(std::size_t i=0;i<11&&i<rank.equipes.size();++i){
            const auto& r=rank.equipes[i];const float y=365.f+static_cast<float>(i)*51.f;
            if(r.equipe=="Mercedes")rounded(335,y-4,736,45,8,sf::Color(0,68,63));
            label(std::to_string(i+1),350,y+7,16,SOFT,true);badge(r.equipe,397,y-1,38);
            label(shortText(r.equipe,22),455,y+6,18,WHITE,true);
            label(std::to_string(r.pontos)+" PTS",959,y+8,16,r.equipe=="Mercedes"?TEAL:SOFT,true);
        }
        for(std::size_t i=0;i<11&&i<rank.pilotos.size();++i){
            const auto& r=rank.pilotos[i];const float y=365.f+static_cast<float>(i)*51.f;
            if(r.equipe=="Mercedes")rounded(1121,y-4,741,45,8,sf::Color(0,68,63));
            label(std::to_string(i+1),1135,y+7,16,SOFT,true);badge(r.equipe,1180,y-1,38);
            label(shortText(r.piloto,26),1238,y+6,18,WHITE,true);
            label(std::to_string(r.pontos)+" PTS",1759,y+8,16,r.equipe=="Mercedes"?TEAL:SOFT,true);
        }
    }
    std::array<std::vector<int>,2> historyPoints() const {
        std::array<std::vector<int>,2> data;
        const auto pilots=championship_.getMercedes().listarPilotos();
        for(std::size_t i=0;i<championship_.quantidadeEtapas();++i){
            const auto& gp=championship_.getCorrida(i);
            if(gp.getEstado()!=EstadoCorrida::FINALIZADA)continue;
            for(std::size_t p=0;p<2;++p){
                int points=0;
                if(p<pilots.size())for(const auto& r:gp.getResultados())
                    if(r.getPiloto().getId()==pilots[p]->getId()){points=r.getPontos();break;}
                data[p].push_back(points);
            }
        }
        return data;
    }
    void lineChart(float x,float y,float w,float h,const std::array<std::vector<int>,2>& data) {
        const std::size_t n=std::max(data[0].size(),data[1].size());
        int maximum=30;
        for(const auto& row:data)for(int value:row)maximum=std::max(maximum,value+5);
        for(int t=0;t<=4;++t){const float yy=y+h-t*h/4.f;
            line(x,yy,x+w,yy,1.f,sf::Color(63,92,96,110));
            label(std::to_string(maximum*t/4),x-34,yy-9,14,SOFT);}
        if(n==0){softText("SIMULE UM GP PARA VER A EVOLUCAO",x+180,y+95,18);return;}
        const std::array<sf::Color,2> colors={TEAL,GOLD};
        for(std::size_t p=0;p<2;++p){
            for(std::size_t i=0;i<data[p].size();++i){
                const float xx=x+(n<=1?.5f:static_cast<float>(i)/(n-1))*w;
                const float yy=y+h-h*data[p][i]/static_cast<float>(maximum);
                disc(xx,yy,5,colors[p]);
                if(i) {const float xp=x+(n<=1?.5f:static_cast<float>(i-1)/(n-1))*w;
                    const float yp=y+h-h*data[p][i-1]/static_cast<float>(maximum);
                    line(xp,yp,xx,yy,3.f,colors[p]);}
            }
        }
        tinyLabel("ETAPA 1",x,y+h+11);tinyLabel("ETAPA "+std::to_string(n),x+w-100,y+h+11);
    }
    void stats() {
        pageHeading("TELEMETRY / INSIGHTS", "ESTATISTICAS", "Analises e graficos baseados nos resultados reais do campeonato.");
        const auto points=historyPoints();
        card(321,287,988,356);label("PONTOS POR GRANDE PREMIO",349,313,23,TEAL,true);
        tinyLabel("RUSSELL",355,355);box(439,361,25,4,TEAL);
        tinyLabel("ANTONELLI",487,355);box(599,361,25,4,GOLD);
        lineChart(395,425,857,159,points);
        card(1331,287,548,356);label("COMPARATIVO DOS PILOTOS",1357,313,21,TEAL,true);
        const auto pilots=championship_.getMercedes().listarPilotos();
        int maxPts=1;for(std::size_t i=0;i<2&&i<pilots.size();++i)maxPts=std::max(maxPts,pilots[i]->getPontos());
        for(std::size_t i=0;i<2&&i<pilots.size();++i){const float y=398.f+i*106.f;
            label(shortText(pilots[i]->getNome(),22),1359,y,17,WHITE,true);
            label(std::to_string(pilots[i]->getPontos())+" PTS",1736,y,17,i?GOLD:TEAL,true);
            progress(1360,y+46,467,pilots[i]->getPontos()/static_cast<float>(maxPts),i?GOLD:TEAL);}
        card(321,664,988,303);label("PONTOS DOS CONSTRUTORES",349,687,22,TEAL,true);
        const auto ranking=championship_.calcularClassificacao();
        const int maxTeam=ranking.equipes.empty()?1:std::max(1,ranking.equipes.front().pontos);
        for(std::size_t i=0;i<5&&i<ranking.equipes.size();++i){const auto& t=ranking.equipes[i];const float y=744.f+i*42.f;
            badge(t.equipe,348,y-2,30);label(shortText(t.equipe,22),389,y+5,17,WHITE,true);
            progress(582,y+17,571,t.pontos/static_cast<float>(maxTeam),t.equipe=="Mercedes"?TEAL:sf::Color(90,134,137));
            label(std::to_string(t.pontos),1178,y+5,17,WHITE,true);}
        card(1331,664,548,303);label("FLUXO FINANCEIRO",1358,687,22,TEAL,true);
        const auto& f=championship_.getMercedes().getFinanceiro();
        const double maxValue=std::max(1.,std::max(f.getReceitasTotais(),f.getDespesasTotais()));
        tinyLabel("RECEITAS",1357,756);label(money(f.getReceitasTotais()),1660,751,16,WHITE,true);
        progress(1359,791,477,static_cast<float>(f.getReceitasTotais()/maxValue),TEAL);
        tinyLabel("DESPESAS",1357,835);label(money(f.getDespesasTotais()),1660,829,16,WHITE,true);
        progress(1359,871,477,static_cast<float>(f.getDespesasTotais()/maxValue),GOLD);
    }
    void field(std::size_t index,float x,float y,float w) {
        const auto& v=inputs_[index];tinyLabel(v.label,x,y);
        const sf::FloatRect area({x,y+25.f},{w,49.f});
        const bool focused=focus_==static_cast<int>(index);
        rounded(x,y+25,w,49,8,focused?sf::Color(28,73,69):sf::Color(32,48,56));
        if(focused)rounded(x,y+25,4,49,2,TEAL);
        label(v.value+(focused&&std::fmod(elapsed_,1.f)<.55f?"|":""),x+14,y+31,19,WHITE);
        actions_.push_back({area,[this,index]{focus_=static_cast<int>(index);}});
    }
    void market() {
        pageHeading("PEOPLE / RECRUITMENT", "MERCADO & CONTRATACOES", "Cadastre funcionarios ou pilotos reservas no elenco real da Mercedes.");
        card(321,287,1008,663);label("CENTRAL DE RECRUTAMENTO",353,313,26,TEAL,true);
        softText("Contratacoes alteram o elenco e a folha salarial.",354,361,16);
        button("FUNCIONARIO",352,403,453,49,[this]{reserveDriver_=false;},!reserveDriver_);
        button("PILOTO RESERVA",825,403,460,49,[this]{reserveDriver_=true;},reserveDriver_);
        field(0,352,478,932);field(1,353,583,181);field(2,557,583,380);field(3,959,583,324);
        if(!reserveDriver_){
            const std::array<const char*,4> names={"ENGENHEIRO","MECANICO","ESTRATEGISTA","CHEFE"};
            for(int i=0;i<4;++i)button(names[i],353+i*235.f,707,217,46,[this,i]{role_=i;},role_==i);
        }else softText("Reservas nao substituem automaticamente os titulares inscritos nos GPs.",357,718,16);
        button("CONFIRMAR CONTRATACAO",353,844,932,70,[this]{hire();},true);
        card(1353,287,524,663);label("ELENCO ATUAL",1383,313,25,TEAL,true);
        const auto pilots=championship_.getMercedes().listarPilotos();
        for(std::size_t i=0;i<6&&i<pilots.size();++i){const float y=394.f+i*67.f;
            badge("Mercedes",1386,y,41);label(shortText(pilots[i]->getNome(),23),1447,y+7,18,WHITE,true);
            tinyLabel(i<2?"TITULAR":"RESERVA",1764,y+13);}
        tinyLabel("FUNCIONARIOS: "+std::to_string(championship_.getMercedes().quantidadeFuncionarios()),1387,901);
    }
    void reports() {
        pageHeading("DATA / INTELLIGENCE", "RELATORIOS & ESTRATEGIA", "Evolucao da equipe, recomendacoes e exportacoes TXT.");
        card(321,287,1558,673);
        const std::array<const char*,3> names={"GERENCIAL","EVOLUCAO","INTELIGENCIA"};
        for(int i=0;i<3;++i)button(names[i],352+i*252.f,311,238,48,[this,i]{reportTab_=i;},reportTab_==i);
        button("EXPORTAR TXT",1398,310,199,48,[this]{exportReport(reportTab_);});
        button("APLICAR MELHORIA",1609,310,241,48,[this]{applyRecommendation();},true);
        std::string report;
        try {if(reportTab_==0)report=RelatorioGerencial::gerar(championship_);
            else if(reportTab_==1)report=evolution_.relatorio();
            else report=InteligenciaEstrategica::gerar(championship_,simulator_);
        }catch(const std::exception& e){report=std::string("RELATORIO INDISPONIVEL: ")+e.what();}
        std::istringstream in(report);std::string row;int n=0;
        while(std::getline(in,row)&&n<18){label(shortText(row,147),363,401+n*28.f,17,WHITE);++n;}
        tinyLabel("PREVIA DO DOCUMENTO  /  USE EXPORTAR PARA VER O RELATORIO COMPLETO",358,918);
    }
    void drawDialog() {
        if(dialog_==Dialog::None)return;
        box(0,0,W,H,sf::Color(0,0,0,218));
        rounded(634,338,652,394,14,sf::Color(29,57,62));
        rounded(636,340,648,390,13,sf::Color(15,32,39));
        box(637,339,646,5,TEAL);
        const bool loading=dialog_==Dialog::Load;
        label(loading?"CARREGAR PROGRESSO":"ENCERRAR GERENCIAMENTO",670,377,35,WHITE,true);
        softText(loading?"O progresso salvo substituira os dados atuais.":"Deseja mesmo fechar o programa?",670,465,19);
        button("CANCELAR",669,627,274,65,[this]{dialog_=Dialog::None;});
        button(loading?"CARREGAR":"SAIR",968,627,274,65,[this,loading]{
            dialog_=Dialog::None;if(loading)load();else window_.close();},true);
    }
    void drawTransition() {
        if(phase_==Phase::Idle)return;
        const float t=phase_==Phase::Out?std::min(1.f,transition_/.16f):
            1.f-std::min(1.f,transition_/.28f);
        box(291,100,1629,921,sf::Color(5,17,22,static_cast<std::uint8_t>(245*t)));
        box(291+1629*t,100,4,921,sf::Color(0,232,207,static_cast<std::uint8_t>(190*t)));
    }
    void render() {
        actions_.clear();window_.clear(BLACK);
        if(backdropOk_)imageCover(backdrop_,291,101,1629,921,sf::Color(255,255,255,100));
        box(291,101,1629,921,sf::Color(6,15,20,170));
        chrome();header();sidebar();
        switch(page_){
            case Page::Home:home();break;
            case Page::Calendar:calendar();break;
            case Page::Race:race();break;
            case Page::Garage:garage();break;
            case Page::Drivers:drivers();break;
            case Page::Team:team();break;
            case Page::Finance:finance();break;
            case Page::Standings:standings();break;
            case Page::Statistics:stats();break;
            case Page::Market:market();break;
            case Page::Reports:reports();break;
            case Page::Count:break;
        }
        footer();drawDialog();drawTransition();window_.display();
    }
};
} // namespace

int main() {
    try {GUI gui;gui.run();return 0;}
    catch(const std::exception& e){std::cerr<<"Falha ao iniciar a GUI: "<<e.what()<<'\n';return 1;}
}
