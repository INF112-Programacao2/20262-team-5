// Mercedes Command Center | Interface grafica independente em SFML 3.
// As operacoes utilizam as classes do mesmo nucleo executado pelo CLI.
#include "Campeonato.hpp"
#include "StaffInicial.hpp"
#include "EvolucaoMercedes.hpp"
#include "InteligenciaEstrategica.hpp"
#include "MoralEquipe.hpp"
#include "Persistencia.hpp"
#include "RelatorioGerencial.hpp"
#include "SimuladorDesempenho.hpp"
#include "Funcionario.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/System/Sleep.hpp>
#include "gui/GerenciadorTexturas.hpp"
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
#include <limits>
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
constexpr float TRANSITION_OUT = .08f;
constexpr float TRANSITION_IN = .42f;
const sf::Color BLACK(8, 13, 19);
const sf::Color BORDER(73, 77, 88);
const sf::Color TEAL(0, 181, 164);
const sf::Color SOFT(174, 178, 188);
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
enum class Dialog { None, Load, Quit, Receita, Despesa, Contrato };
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
        // A janela nao possui o estilo Resize nem o botao de maximizar.
        window_.setFramerateLimit(60);

        // Centraliza a janela na resolucao atual do monitor.
        const auto desktop = sf::VideoMode::getDesktopMode();
        const auto windowSize = window_.getSize();
        window_.setPosition({
            (static_cast<int>(desktop.size.x) - static_cast<int>(windowSize.x)) / 2,
            (static_cast<int>(desktop.size.y) - static_cast<int>(windowSize.y)) / 2
        });

        ajustarViewport(window_.getSize());

        championship_.carregarDadosPredefinidos();
        morale_ = std::make_unique<MoralEquipe>(championship_);
        inputs_ = {{{"NOME COMPLETO", "", 36}, {"IDADE", "25", 2},
                    {"SALARIO MENSAL", "12000", 10}, {"HABILIDADE", "85", 3}}};
        loadAssets();
        collectStaffIds();
    }

    void run() {
        // Solicita a centralizacao novamente depois de exibir a janela.
        window_.setVisible(true);
        window_.clear(sf::Color::Black);
        window_.display();
        sf::sleep(sf::milliseconds(300));

        const auto desktop = sf::VideoMode::getDesktopMode();
        const auto size = window_.getSize();
        const int x = (static_cast<int>(desktop.size.x) - static_cast<int>(size.x)) / 2;
        const int y = (static_cast<int>(desktop.size.y) - static_cast<int>(size.y)) / 2;
        window_.setPosition({x, y});

        if (playIntroVideo()) introElapsed_ = 1.8f;
        if (!window_.isOpen()) return;
        loadAudio();
        sf::Clock clock;
        while (window_.isOpen()) {
            while (auto event = window_.pollEvent()) {
                if (event->is<sf::Event::Closed>()) dialog_ = Dialog::Quit;
                else if (auto* resized = event->getIf<sf::Event::Resized>()) {
                    ajustarViewport(resized->size);
                } else if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (raceOpen_ && dialog_ == Dialog::None) {
                        if (key->code == sf::Keyboard::Key::Escape) closeRace();
                        else if (key->code == sf::Keyboard::Key::M) toggleEngineAudio();
                        continue;
                    }
                    if (dialog_ == Dialog::None && focus_ < 0) {
                        if (key->code == sf::Keyboard::Key::M) { toggleRaceAudio(); continue; }
                        if (key->code == sf::Keyboard::Key::N) { changeMusic(1); continue; }
                        if (key->code == sf::Keyboard::Key::B) { changeMusic(-1); continue; }
                        if (key->code == sf::Keyboard::Key::F7) { adjustMusicVolume(-10.f); continue; }
                        if (key->code == sf::Keyboard::Key::F8) { adjustMusicVolume(10.f); continue; }
                    }
                    if (page_ == Page::Team && phase_ == Phase::Idle && dialog_ == Dialog::None) {
                        if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::Right) {
                            turnStaffCard(key->code == sf::Keyboard::Key::Right ? 1 : -1);
                            continue;
                        }
                    }
                    if (dialog_ == Dialog::Contrato) {
                        if (key->code == sf::Keyboard::Key::Escape) dialog_ = Dialog::None;
                        else if (key->code == sf::Keyboard::Key::Tab) contractFocus_ = (contractFocus_ + 1) % 3;
                        else if (key->code == sf::Keyboard::Key::Backspace && !contractInputs_[contractFocus_].empty()) contractInputs_[contractFocus_].pop_back();
                        else if (key->code == sf::Keyboard::Key::Enter) submitContract();
                        continue;
                    }
                    if (dialog_ == Dialog::Receita || dialog_ == Dialog::Despesa) {
                        if (key->code == sf::Keyboard::Key::Escape) dialog_ = Dialog::None;
                        else if (key->code == sf::Keyboard::Key::Tab) financeFocus_ = 1 - financeFocus_;
                        else if (key->code == sf::Keyboard::Key::Backspace && !financeInputs_[financeFocus_].empty()) financeInputs_[financeFocus_].pop_back();
                        else if (key->code == sf::Keyboard::Key::Enter) submitFinance();
                        continue;
                    }
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (dialog_ != Dialog::None) dialog_ = Dialog::None;
                        else if (!selectedTeam_.empty()) selectedTeam_.clear();
                        else changePage(Page::Home);
                    } else if (key->code == sf::Keyboard::Key::F5) save();
                    else if (key->code == sf::Keyboard::Key::F9) dialog_ = Dialog::Load;
                    else if (key->code == sf::Keyboard::Key::Backspace && focus_ >= 0) {
                        auto& v = inputs_[static_cast<std::size_t>(focus_)].value;
                        if (!v.empty()) v.pop_back();
                    }
                } else if (auto* typed = event->getIf<sf::Event::TextEntered>()) {
                    if (dialog_ == Dialog::Contrato) {
                        const auto c = typed->unicode;
                        auto& value = contractInputs_[contractFocus_];
                        if (value.size() < 16 && ((c >= '0' && c <= '9') ||
                            (contractFocus_ != 0 && (c == '.' || c == ',')))) value.push_back(static_cast<char>(c));
                        continue;
                    }
                    if (dialog_ == Dialog::Receita || dialog_ == Dialog::Despesa) {
                        const auto c = typed->unicode;
                        auto& value = financeInputs_[financeFocus_];
                        if (c >= 32 && c <= 126 && value.size() < (financeFocus_ == 0 ? 36u : 16u) &&
                            (financeFocus_ == 0 || (c >= '0' && c <= '9') || c == '.' || c == ','))
                            value.push_back(static_cast<char>(c));
                        continue;
                    }
                    if (focus_ >= 0 && page_ == Page::Market && dialog_ == Dialog::None) {
                        auto& input = inputs_[static_cast<std::size_t>(focus_)];
                        const auto c = typed->unicode;
                        if (c >= 32 && c <= 126 && input.value.size() < input.limit &&
                            (focus_ == 0 || (c >= '0' && c <= '9'))) {
                            input.value.push_back(static_cast<char>(c));
                        }
                    }
                } else if (auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button != sf::Mouse::Button::Left || phase_ != Phase::Idle || introElapsed_ < 1.8f) continue;
                    const auto p = window_.mapPixelToCoords(click->position);
                    if (dialog_ == Dialog::Contrato &&
                        !sf::FloatRect({1100.f, 270.f}, {800.f, 700.f}).contains(p)) continue;
                    if (dialog_ != Dialog::None && dialog_ != Dialog::Contrato &&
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
    GerenciadorTexturas assets_;
    struct RaceEntry {
        std::string id, name, team, code;
        int grid, position, laps, points;
        bool finished, disqualified;
        double time;
    };
    std::vector<RaceEntry> raceEntries_;
    std::string raceCircuit_;
    int raceLaps_ = 0;
    bool raceOpen_ = false, raceSkipped_ = false;
    sf::Clock raceClock_;
    sf::Music raceAudio_;
    bool raceMuted_ = false, resumeRadio_ = false;
    std::string raceWeather_, raceCountry_;
    std::vector<std::filesystem::path> raceFrames_;
    sf::Texture raceFrame_;
    std::size_t raceFrameIndex_ = std::numeric_limits<std::size_t>::max();
    struct MusicTrack {
        std::filesystem::path path;
        float start = 0.f;
        float duration = 0.f;
    };
    sf::Music menuMusic_;
    std::vector<MusicTrack> playlist_;
    std::size_t trackIndex_ = 0;
    bool musicReady_ = false, muted_ = false;
    float musicVolume_ = 80.f;
    float trackEnd_ = 0.f, trackLength_ = 0.f, musicNotice_ = 0.f;
    bool musicChecked_ = false, musicLoop_ = false;
    sf::Clock musicClock_;
    float introElapsed_ = 0.f;

    std::map<std::string, std::string> circuitPaths_;
    std::map<std::string, std::string> backgrounds_;
    std::size_t rankingPage_ = 0;
    std::size_t financePage_ = 0;
    int financeFilter_ = 0;
    std::array<std::string, 3> contractInputs_;
    std::string contractId_, contractError_;
    int contractFocus_ = 0;
    float contractPanelSlide_ = 1.f;
    std::array<std::string, 2> financeInputs_;
    int financeFocus_ = 0;
    std::string financeError_;
    std::string selectedTeam_;
    sf::Font body_;
    sf::Font heading_;
    bool customHeading_ = false;
    sf::Texture backdrop_;
    std::array<sf::Texture, 2> portraits_;
    std::array<bool, 2> portraitsOk_{};
    bool backdropOk_ = false;
    std::map<std::string, std::unique_ptr<sf::Texture>> emblems_;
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
    std::size_t staffSelected_ = 0;
    std::size_t staffTarget_ = 0;
    float staffSlide_ = 1.f;
    int staffSlideDirection_ = 1;
    std::map<std::string, std::unique_ptr<sf::Texture>> whiteCardEmblems_;
    std::size_t driverIndex_ = 0;
    int calendarPage_ = -1;
    bool seasonRunning_ = false;
    float seasonDelay_ = 0.f;
    int reportTab_ = 0;
    int tireStart_ = 1;
    int tireEnd_ = 2;
    int pitLap_ = 10;
    std::string status_ = "SISTEMA PRONTO  /  MERCEDES COMMAND CENTER ONLINE";
    std::string observedStatus_ = status_;
    std::string notificationText_;
    float notificationTime_ = 0.f;
    // A notificacao acompanha o retorno das operacoes, sem alterar o nucleo.
    void updateNotification(float delta) {
        notificationTime_ = std::max(0.f, notificationTime_ - delta);
        if (status_ == observedStatus_) return;
        observedStatus_ = status_;
        if (status_.rfind("SIMULANDO TEMPORADA",0)==0) return;
        notificationText_ = status_;
        notificationTime_ = 4.f;
    }
    void drawNotification() {
        if (notificationTime_ <= 0.f || raceOpen_ || dialog_ != Dialog::None || seasonRunning_) return;
        const float enter = std::clamp((4.f-notificationTime_)/.3f,0.f,1.f);
        const float exit = std::clamp(notificationTime_/.3f,0.f,1.f);
        const float visibility = std::min(enter,exit);
        const float x = 1390.f + 550.f*std::pow(1.f-visibility,3.f);
        const float y = 100.f;
        const bool error = notificationText_.rfind("ERRO:",0)==0;
        const bool warning = error || notificationText_.find("RECUSADA")!=std::string::npos ||
            notificationText_.find("INDISPONIVEL")!=std::string::npos ||
            notificationText_.find("INSUFICIENTE")!=std::string::npos ||
            notificationText_.rfind("NAO ",0)==0 || notificationText_.rfind("EM PISTA SECA",0)==0 ||
            notificationText_.rfind("DIGITE",0)==0 || notificationText_.rfind("IDADE",0)==0 ||
            notificationText_.find("NAO REALIZADO")!=std::string::npos;
        const auto accent = error ? sf::Color(245,115,125) : warning ? GOLD : TEAL;
        rounded(x,y,496,122,18,sf::Color(14,23,31,248),sf::Color(255,255,255,45));
        label(error?"ERRO":warning?"ATENCAO":"COMMAND CENTER",x+20,y+12,17,accent,true);
        // Quebra por palavras para manter a mensagem dentro do painel.
        std::istringstream words(notificationText_);
        std::string word, row;
        float textY=y+43.f;
        while(words>>word) {
            if(!row.empty() && row.size()+word.size()+1>43) {
                label(row,x+20,textY,16,WHITE); textY+=23.f; row.clear();
                if(textY>y+89.f) break;
            }
            if(!row.empty()) row+=' ';
            row+=word;
        }
        if(!row.empty() && textY<=y+89.f) label(shortText(row,43),x+20,textY,16,WHITE);
        box(x+20,y+112,456*notificationTime_/4.f,3,accent);
    }

    std::string driverCode(const std::string& id) const {
        static const std::map<std::string, std::string> codes = {
            {"63","rus"},{"12","ant"},{"1","nor"},{"81","pia"},
            {"16","lec"},{"44","ham"},{"3","ver"},{"6","had"},
            {"14","alo"},{"18","str"},{"10","gas"},{"43","col"},
            {"23","alb"},{"55","sai"},{"31","oco"},{"87","bea"},
            {"30","law"},{"41","lin"},{"27","hul"},{"5","bor"},
            {"11","per"},{"77","bot"}
        };
        auto it = codes.find(id);
        return it == codes.end() ? "" : it->second;
    }
    std::string countryCode(const std::string& country) const {
        static const std::map<std::string,std::string> codes = {
            {"Australia","AU"},{"China","CN"},{"Japao","JP"},
            {"Bahrein","BH"},{"Arabia Saudita","SA"},{"Estados Unidos","US"},
            {"Canada","CA"},{"Monaco","MC"},{"Espanha","ES"},{"Austria","AT"},
            {"Reino Unido","GB"},{"Belgica","BE"},{"Hungria","HU"},
            {"Paises Baixos","NL"},{"Italia","IT"},{"Azerbaijao","AZ"},
            {"Singapura","SG"},{"Mexico","MX"},{"Brasil","BR"},{"Catar","QA"},
            {"Emirados Arabes","AE"},{"Portugal","PT"}
        };
        auto it = codes.find(country);
        return it == codes.end() ? country : it->second;
    }
    // Indexa os caminhos uma unica vez; carrega apenas as imagens usadas.
    void indexCircuits() {
        namespace fs = std::filesystem;
        static const std::map<std::string,std::vector<std::string>> aliases = {
            {"Albert Park",{"melbourne","albert-park"}}, {"Shanghai",{"shanghai"}},
            {"Suzuka",{"suzuka"}}, {"Sakhir",{"bahrain","sakhir"}},
            {"Jeddah",{"jeddah"}}, {"Miami",{"miami"}},
            {"Gilles Villeneuve",{"montreal","gilles-villeneuve"}}, {"Monaco",{"monaco","monte-carlo"}},
            {"Barcelona",{"barcelona","catalunya"}}, {"Red Bull Ring",{"spielberg","red-bull-ring"}},
            {"Silverstone",{"silverstone"}}, {"Spa-Francorchamps",{"spa-francorchamps","spa"}},
            {"Hungaroring",{"hungaroring","budapest"}}, {"Zandvoort",{"zandvoort"}},
            {"Monza",{"monza"}}, {"Baku",{"baku"}}, {"Marina Bay",{"marina-bay","singapore"}},
            {"COTA",{"austin","americas"}}, {"Hermanos Rodriguez",{"mexico","hermanos-rodriguez"}},
            {"Interlagos",{"interlagos","sao-paulo"}}, {"Las Vegas",{"las-vegas"}},
            {"Lusail",{"lusail","losail"}}, {"Yas Marina",{"yas-marina","abu-dhabi"}},
            {"Portimao",{"portimao","algarve"}}
        };
        const fs::path root("assets/circuits");
        if (!fs::is_directory(root)) return;
        std::map<std::string,int> scores;
        for (const auto& entry : fs::recursive_directory_iterator(root)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".png") continue;
            const auto path = entry.path().lexically_relative(root).generic_string();
            auto normalized = path;
            std::replace(normalized.begin(), normalized.end(), '_', '-');
            for (const auto& item : aliases) {
                bool match = false;
                for (const auto& alias : item.second)
                    if (normalized.find(alias) != std::string::npos) match = true;
                if (!match) continue;
                int score = 0;
                for (std::size_t i=0; i+4<=normalized.size(); ++i) {
                    const auto year = normalized.substr(i,4);
                    if ((year.substr(0,2)=="19" || year.substr(0,2)=="20") &&
                        std::all_of(year.begin(),year.end(),[](char ch){return ch>='0' && ch<='9';}))
                        score = std::max(score,std::min(2026,std::stoi(year)));
                }
                if (normalized.find("white") != std::string::npos) score += 1;
                if (!circuitPaths_.count(item.first) || score > scores[item.first] ||
                    (score == scores[item.first] && path < circuitPaths_[item.first])) {
                    circuitPaths_[item.first] = path;
                    scores[item.first] = score;
                }
            }
        }
    }
    void drawCircuit(const std::string& name,float x,float y,float w,float h) {
        auto it = circuitPaths_.find(name);
        if (it != circuitPaths_.end()) {
            if (const auto* tex = assets_.carregar("circuits/"+it->second)) {
                imageFit(*tex,x,y,w,h,WHITE);
                return;
            }
        }
        softText("TRACADO INDISPONIVEL",x+10,y+h/2,16);
    }
    // Overall de interface: media dos atributos existentes, sem alterar a simulacao.
    int overall(const Piloto& pilot) const {
        return static_cast<int>(std::lround(std::clamp(
            (pilot.getHabilidade()+pilot.getConsistencia())/2.0,0.0,100.0)));
    }
    sf::Color teamColor(const std::string& team) const {
        static const std::map<std::string,sf::Color> colors={
            {"Mercedes",{0,181,164}}, {"Ferrari",{215,30,46}},
            {"McLaren",{255,128,0}}, {"Red Bull",{50,72,158}},
            {"Aston Martin",{0,112,87}}, {"Alpine",{45,130,204}},
            {"Williams",{44,100,231}}, {"Haas",{193,45,52}},
            {"Racing Bulls",{75,108,210}}, {"Audi",{190,42,52}},
            {"Cadillac",{171,148,93}}
        };
        const auto it=colors.find(team);
        return it==colors.end()?TEAL:it->second;
    }
    std::string driverCountry(const std::string& code) const {
        static const std::map<std::string,std::string> countries={
            {"rus","GB"},{"ant","IT"},{"nor","GB"},{"pia","AU"},
            {"lec","MC"},{"ham","GB"},{"ver","NL"},{"had","FR"},
            {"alo","ES"},{"str","CA"},{"gas","FR"},{"col","AR"},
            {"alb","TH"},{"sai","ES"},{"oco","FR"},{"bea","GB"},
            {"law","NZ"},{"lin","GB"},{"hul","DE"},{"bor","BR"},
            {"per","MX"},{"bot","FI"}
        };
        const auto it=countries.find(code);
        return it==countries.end()?"":it->second;
    }
    void drawDriver(const std::string& id,const std::string& team,float x,float y,float w,float h) {
        const auto accent=teamColor(team);
        const auto code=driverCode(id);
        const sf::Texture* photo=code.empty()?nullptr:assets_.piloto(code);
        if(!photo && team=="Mercedes") {
            if(id=="63" && portraitsOk_[0]) photo=&portraits_[0];
            if(id=="12" && portraitsOk_[1]) photo=&portraits_[1];
        }
        if(photo){
            const auto z=photo->getSize();
            if(z.x && z.y){
                // Recorte superior: prioriza rosto e busto, sem deformar a foto.
                const int sw=static_cast<int>(z.x), sh=static_cast<int>(z.y);
                const float ratio=w/h;
                int ch=std::max(1,std::min(sh,static_cast<int>(sh*.48f)));
                int cw=std::max(1,static_cast<int>(ch*ratio));
                if(cw>sw){cw=sw;ch=std::max(1,std::min(sh,static_cast<int>(cw/ratio)));}
                sf::Sprite sprite(*photo);
                sprite.setTextureRect(sf::IntRect({(sw-cw)/2,0},{cw,ch}));
                const float scale=std::min(w/cw,h/ch);
                sprite.setScale({scale,scale});
                sprite.setPosition({x+(w-cw*scale)/2.f,y+(h-ch*scale)/2.f});
                window_.draw(sprite);
            }
        }else label("SEM FOTO",x+12,y+h*.5f,16,SOFT);
        // O emblema branco fica sobre o retrato, com tamanho uniforme.
        const float mark=std::min(46.f,w*.14f);
        cardEmblem(team,x+14,y+14,mark);
        const auto* squad=championship_.buscarEquipe(team);
        if(squad) if(const auto* pilot=squad->buscarPiloto(id)){
            box(x+w-88,y+10,78,65,sf::Color(8,13,19,220));
            label("OVR",x+w-76,y+11,14,SOFT,true);
            label(std::to_string(overall(*pilot)),x+w-76,y+27,33,accent,true);
        }
    }
    void driverCard(const Piloto& pilot,const std::string& team,float x,float y,float w,float h){
        const float footer=100.f;
        // O fundo acompanha a equipe atual do piloto, inclusive apos contratacoes.
        const auto* background = assets_.carregar("cards/backgrounds/" + slug(team) + ".png");
        if (background) {
            imageCover(*background,x,y,w,h);
        } else {
            // Mantem a carta utilizavel quando o arquivo de imagem esta ausente.
            box(x,y,w,h,sf::Color(29,30,34));
        }
        drawDriver(pilot.getId(),team,x,y,w,h-footer);
        box(x,y+h-footer,w,footer,sf::Color(8,13,19,205));
        box(x,y+h-footer,w,4,teamColor(team));
        const auto country=driverCountry(driverCode(pilot.getId()));
        if(!country.empty()) flag(country,x+12,y+h-footer+13,30);
        label("#"+pilot.getId(),x+50,y+h-footer+16,19,SOFT,true);
        // Ajuste pela largura real da fonte, mantendo nomes longos dentro da carta.
        const sf::Font& font = customHeading_ ? heading_ : body_;
        sf::Text name(font, pilot.getNome(), 31);
        name.setStyle(sf::Text::Bold);
        while (name.getLocalBounds().size.x > w - 24.f && name.getCharacterSize() > 16)
            name.setCharacterSize(name.getCharacterSize() - 1);
        name.setPosition({x+12,y+h-footer+48});
        name.setFillColor(WHITE);
        window_.draw(name);
        label(std::to_string(pilot.getPontos())+" PTS",x+w-88,y+h-footer+17,17,WHITE,true);
    }
    void drawTeamDetails(){
        if(selectedTeam_.empty()) return;
        const auto* team=championship_.buscarEquipe(selectedTeam_);
        if(!team){selectedTeam_.clear();return;}
        actions_.clear();
        box(0,0,W,H,sf::Color(0,0,0,205));
        card(390,100,1140,880,sf::Color(18,24,30));
        badge(team->getNome(),430,127,80);
        label(team->getNome(),530,142,42,WHITE,true);
        const auto pilots=team->listarPilotos();
        const auto count=std::min<std::size_t>(2,pilots.size());
        double total=0.;
        for(std::size_t i=0;i<count;++i){
            driverCard(*pilots[i],team->getNome(),455+i*525.f,250,485,600);
            total+=overall(*pilots[i]);
        }
        if(count) label("OVERALL MEDIO: "+fixed(total/count,1),455,881,27,WHITE,true);
        button("FECHAR",1240,880,240,55,[this]{selectedTeam_.clear();},true);
        tinyLabel("CONSULTA DE EQUIPE / ESC PARA VOLTAR",455,930);
    }
    void ajustarViewport(sf::Vector2u tamanho) {
        if (!tamanho.x || !tamanho.y) return;
        const float proporcao = W / H;
        const float janela = static_cast<float>(tamanho.x) / tamanho.y;
        const float largura = std::min(1.f, proporcao / janela);
        const float altura = std::min(1.f, janela / proporcao);
        sf::View view(sf::FloatRect({0.f, 0.f}, {W, H}));
        view.setViewport(sf::FloatRect({(1.f-largura)/2.f, (1.f-altura)/2.f},
                                      {largura, altura}));
        window_.setView(view);
    }
    void indexBackgrounds() {
        namespace fs=std::filesystem;
        for (const std::string name : {"dashboard","calendar","race","cars","drivers","staff","finance","standings","statistics","market","reports"}) {
            const fs::path folder=fs::path("assets/backgrounds")/name;
            if (!fs::is_directory(folder)) continue;
            for (const auto* file : {"background.jpg", "background.jpeg", "background.png", "mercedes.jpg", "mercedes.png"}) {
                const auto path=folder/file;
                if (fs::is_regular_file(path)) {
                    backgrounds_[name]=path.lexically_relative("assets/backgrounds").generic_string();
                    break;
                }
            }
        }
    }
    bool openFont(sf::Font& font, const std::vector<std::string>& paths) {
        for (const auto& path : paths) if (font.openFromFile(path)) return true;
        return false;
    }
    void loadAssets() {
        if (!openFont(body_, {"assets/fonts/TitilliumWeb-Regular.ttf",
             "assets/fonts/SpaceGrotesk-Regular.ttf",
             "assets/fonts/SpaceGrotesk-VariableFont_wght.ttf",
             "assets/fonts/BarlowCondensed-Regular.ttf",
             "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
             "C:/Windows/Fonts/arial.ttf"})) {
            throw std::runtime_error("Fonte base nao encontrada. Leia README_GUI.md.");
        }
        customHeading_ = openFont(heading_, {
            "assets/fonts/Formula1-Bold.otf", "assets/fonts/Formula1-Bold.ttf",
            "assets/fonts/Oxanium.ttf", "assets/fonts/TitilliumWeb-Bold.ttf",
            "assets/fonts/KinnHeavy.ttf", "assets/fonts/KinnHeavy.otf",
            "assets/fonts/Kinn-Heavy.otf", "assets/fonts/BarlowCondensed-Bold.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "C:/Windows/Fonts/arialbd.ttf"});
        indexCircuits();
        indexBackgrounds();
        for (const auto* arquivo : {"assets/backgrounds/mercedes.jpg",
                                    "assets/backgrounds/mercedes.png"}) {
            if (std::filesystem::is_regular_file(arquivo) && backdrop_.loadFromFile(arquivo)) {
                backdropOk_ = true;
                backdrop_.setSmooth(true);
                break;
            }
        }
        portraitsOk_[0] = portraits_[0].loadFromFile("assets/images/pilotos/russell.jpg");
        portraitsOk_[1] = portraits_[1].loadFromFile("assets/images/pilotos/antonelli.jpg");
        trackOk_ = track_.loadFromFile("assets/images/track_decorative.png");
        const std::array<std::string, 11> names = {"Mercedes","McLaren","Ferrari","Red Bull",
            "Aston Martin","Alpine","Williams","Haas","Racing Bulls","Audi","Cadillac"};
        for (const auto& name : names) {
            auto texture = std::make_unique<sf::Texture>();
            if (texture->loadFromFile("assets/teams/" + slug(name) + ".png"))
                emblems_.emplace(name, std::move(texture));
        }
        const std::array<const char*, 11> menuIcons={
            "dashboard", "calendar", "race", "cars", "drivers", "staff", "finance",
            "standings", "statistics", "scouting", "contracts"
        };
        for(std::size_t i=0;i<menuIcons.size();++i)
            navIconsOk_[i]=navIcons_[i].loadFromFile(
                std::string("assets/icons/nav/")+menuIcons[i]+".png");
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
        seasonRunning_ = false;
        next_ = p; phase_ = Phase::Out; transition_ = 0.f; focus_ = -1;
    }
    void update(float dt) {
        const float delta = std::clamp(dt, 0.f, .08f);
        elapsed_ += delta;
        introElapsed_ = std::min(1.8f, introElapsed_ + delta);
        if (!raceOpen_) updateMusic(delta);
        contractPanelSlide_ = std::min(1.f, contractPanelSlide_ + delta * 5.f);
        if (staffSlide_ < 1.f) {
            staffSlide_ = std::min(1.f, staffSlide_ + delta / .36f);
            if (staffSlide_ >= .5f) staffSelected_ = staffTarget_;
        }
        if (seasonRunning_ && page_ == Page::Calendar && dialog_ == Dialog::None && phase_ == Phase::Idle) {
            seasonDelay_ += delta;
            if (seasonDelay_ >= .18f) {
                seasonDelay_ = 0.f;
                simulateSeasonStep();
            }
        }
        if (!raceOpen_) updateNotification(delta);
        transition_ += delta;
        if (phase_ == Phase::Out && transition_ >= TRANSITION_OUT) {
            page_ = next_; phase_ = Phase::In; transition_ = 0.f;
        } else if (phase_ == Phase::In && transition_ >= TRANSITION_IN) {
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
        // Compensa a escala da janela fisica sem alterar a geometria do layout.
        const unsigned enlarged = size >= 30 ? size + 3 : size >= 17 ? size + 2 : size + 1;
        sf::Text t(font,s,enlarged);t.setFillColor(c);t.setPosition({x,y});
        if (heavy) t.setStyle(sf::Text::Bold);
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
        // A estrela branca da Mercedes mantem contraste sobre qualquer fundo.
        if (team=="Mercedes") {
            const float cx=x+size/2.f, cy=y+size/2.f;
            disc(cx,cy,size*.49f,sf::Color(9,13,18,235));
            sf::CircleShape ring(size*.40f,64);
            ring.setPosition({cx-size*.40f,cy-size*.40f});
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(size*.035f);
            ring.setOutlineColor(sf::Color::White);
            window_.draw(ring);
            for (int i=0;i<3;++i) {
                const float angle=-PI/2.f+i*2.f*PI/3.f;
                const float dx=std::cos(angle),dy=std::sin(angle);
                sf::ConvexShape spoke(3);
                spoke.setPoint(0,{cx+dx*size*.39f,cy+dy*size*.39f});
                spoke.setPoint(1,{cx-dy*size*.063f,cy+dx*size*.063f});
                spoke.setPoint(2,{cx+dy*size*.063f,cy-dx*size*.063f});
                spoke.setFillColor(sf::Color::White);
                window_.draw(spoke);
            }
            return;
        }
        const auto it=emblems_.find(team);
        if (it!=emblems_.end()) imageFit(*it->second,x,y,size,size);
        else { disc(x+size/2,y+size/2,size/2,sf::Color(18,85,85));
               label(team.substr(0,std::min<std::size_t>(2,team.size())),x+size/5,y+size/4,19,WHITE,true); }
    }
    void cardEmblem(const std::string& team,float x,float y,float size) {
        if (team=="Mercedes") {
            badge(team,x,y,size);
            return;
        }
        auto cached=whiteCardEmblems_.find(team);
        if (cached==whiteCardEmblems_.end()) {
            const sf::Texture* source=assets_.silhueta(slug(team));
            if (!source) {
                const auto it=emblems_.find(team);
                if (it!=emblems_.end()) source=it->second.get();
            }
            if (source) {
                auto image=source->copyToImage();
                const auto dimensions=image.getSize();
                bool transparent=false, visible=false;
                for (unsigned j=0;j<dimensions.y;++j)
                    for (unsigned i=0;i<dimensions.x;++i) {
                        const auto pixel=image.getPixel({i,j});
                        transparent |= pixel.a==0;
                        visible |= pixel.a>0;
                        image.setPixel({i,j},sf::Color(255,255,255,pixel.a));
                    }
                // Preserva o canal alfa: uma imagem opaca nao vira um quadrado branco.
                if (transparent && visible) {
                    auto texture=std::make_unique<sf::Texture>();
                    if (texture->loadFromImage(image)) {
                        texture->setSmooth(true);
                        cached=whiteCardEmblems_.emplace(team,std::move(texture)).first;
                    }
                }
            }
            if (cached==whiteCardEmblems_.end())
                cached=whiteCardEmblems_.emplace(team,nullptr).first;
        }
        if (cached->second) {
            disc(x+size/2.f,y+size/2.f,size*.56f,sf::Color(8,13,19,205));
            imageFit(*cached->second,x,y,size,size,sf::Color::White);
        } else {
            // Emblema original quando nao existe uma silhueta transparente.
            badge(team,x,y,size);
        }
    }
    void flag(const std::string& country,float x,float y,float size) {
        const auto code=countryCode(country);
        const auto roundPath="flags/round/"+code+".png";
        const auto lowerPath="flags/round/"+slug(code)+".png";
        const sf::Texture* texture=nullptr;
        for(const auto& path : {roundPath,lowerPath}) {
            if(std::filesystem::is_regular_file("assets/"+path)) {
                texture=assets_.carregar(path);
                if(texture) break;
            }
        }
        // A imagem circular pronta conserva seu canal alfa e suas proporcoes.
        if(texture) {
            imageFit(*texture,x,y,size,size);
            return;
        }
        sf::CircleShape circle(size/2.f,64);
        circle.setPosition({x,y});
        circle.setFillColor(sf::Color(26,38,46));
        circle.setOutlineThickness(1.f);
        circle.setOutlineColor(sf::Color(196,204,211,110));
        window_.draw(circle);
        auto name=country;
        std::replace(name.begin(),name.end(),' ','_');
        const auto path="flags/"+name+".png";
        if(std::filesystem::is_regular_file("assets/"+path)) {
            if(const auto* rectangular=assets_.carregar(path)) {
                const float side=size*.68f;
                imageFit(*rectangular,x+(size-side)/2,y+(size-side)/2,side,side);
                return;
            }
        }
        const auto& font=customHeading_?heading_:body_;
        sf::Text abbreviation(font,code.substr(0,2),static_cast<unsigned>(size*.38f));
        abbreviation.setFillColor(WHITE);
        const auto bounds=abbreviation.getLocalBounds();
        abbreviation.setPosition({x+(size-bounds.size.x)/2-bounds.position.x,
                                  y+(size-bounds.size.y)/2-bounds.position.y});
        window_.draw(abbreviation);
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
        rounded(x,y,w,h,14,background,sf::Color(180,210,215,45));
        // O estado ativo ocupa o botao inteiro, sem faixa lateral.
        const sf::Font& font = primary && customHeading_ ? heading_ : body_;
        sf::Text caption(font,title,20);
        if (primary) caption.setStyle(sf::Text::Bold);
        while (caption.getLocalBounds().size.x > w - 12.f && caption.getCharacterSize() > 10)
            caption.setCharacterSize(caption.getCharacterSize() - 1);
        const auto bounds = caption.getLocalBounds();
        caption.setPosition({x+(w-bounds.size.x)/2.f-bounds.position.x,
                             y+(h-bounds.size.y)/2.f-bounds.position.y});
        caption.setFillColor(enabled?WHITE:SOFT);
        window_.draw(caption);
        if(enabled)actions_.push_back({rect,std::move(callback)});
    }
    void softText(const std::string& str,float x,float y,unsigned sz=17) {
        label(str,x,y,sz,SOFT);
    }
    void title(const std::string& heading,const std::string& subtitle) {
        label(heading,42,141,42,WHITE,true);
        softText(subtitle,46,200,17);

    }
    std::string currentDate() const {
        if (const Corrida* gp=championship_.getCorridaAtual()) return gp->getData();
        if (championship_.quantidadeEtapas())
            return championship_.getCorrida(championship_.quantidadeEtapas()-1).getData();
        return "2026-01-01";
    }
    void action(const std::function<void()>& work) {
        observedStatus_.clear();
        try {work();} catch(const std::exception& e) {status_=std::string("ERRO: ")+e.what();}
    }
    void simulate() {
        action([this] {
            const Corrida* gp=championship_.getCorridaAtual();
            if (!gp) {status_="TEMPORADA CONCLUIDA";return;}
            if (gp->getEstado()!=EstadoCorrida::NAO_INICIADA) {
                status_="ESTE GP JA FOI SIMULADO; AVANCE A ETAPA";return;
            }
            std::map<std::string,int> grid;
            int index=0;
            for (std::size_t i=0;i<championship_.quantidadeEquipes();++i)
                for (const auto* pilot:championship_.getEquipe(i).listarPilotos())
                    if(pilot) grid[pilot->getId()]=index++;
            morale_->sincronizar(championship_);
            championship_.simularEtapa(simulator_,morale_.get());
            morale_->registrarResultado(championship_,championship_.getCorrida(championship_.getEtapaAtual()));
            evolution_.registrar(championship_);
            status_="GP SIMULADO - RESULTADOS E GRAFICOS ATUALIZADOS";
            openRace(championship_.getCorrida(championship_.getEtapaAtual()),grid);
        });
    }
    // Usa as mesmas etapas e atualizacoes da simulacao individual, sem replay.
    void simulateSeasonStep() {
        try {
            if (championship_.temporadaFinalizada()) {
                seasonRunning_=false;status_="TEMPORADA FINALIZADA";return;
            }
            const auto* gp=championship_.getCorridaAtual();
            if (!gp) throw std::logic_error("Etapa indisponivel.");
            if (gp->getEstado()==EstadoCorrida::NAO_INICIADA) {
                morale_->sincronizar(championship_);
                championship_.simularEtapa(simulator_,morale_.get());
                morale_->registrarResultado(championship_,championship_.getCorrida(championship_.getEtapaAtual()));
                evolution_.registrar(championship_);
            }
            championship_.avancarEtapa();
            seasonRunning_=!championship_.temporadaFinalizada();
            const auto next=championship_.getEtapaAtual();
            calendarPage_=-1;
            status_=seasonRunning_?"SIMULANDO TEMPORADA - "+std::to_string(next)+" ETAPAS CONCLUIDAS":
                "TEMPORADA FINALIZADA - CONSULTE A CLASSIFICACAO";
        } catch(const std::exception& e) {
            seasonRunning_=false;status_=std::string("ERRO: ")+e.what();
        }
    }
    // Reproduz a abertura antes de iniciar a radio e o menu principal.
    bool playIntroVideo() {
        namespace fs = std::filesystem;
        constexpr float fps = 30.f;
        const fs::path folder("assets/videos/intro");
        std::vector<fs::path> frames;
        std::error_code error;
        for (fs::directory_iterator it(folder / "frames", error), end;
             !error && it != end; it.increment(error)) {
            const auto name = it->path().filename().string();
            if (name.rfind("frame_", 0) == 0 && it->path().extension() == ".jpg")
                frames.push_back(it->path());
        }
        std::sort(frames.begin(), frames.end());
        if (frames.empty()) return false;

        sf::Texture frame;
        if (!frame.loadFromFile(frames.front())) return false;
        frame.setSmooth(true);
        sf::Music audio;
        const auto audioPath = folder / "audio.ogg";
        const bool hasAudio = fs::is_regular_file(audioPath, error) && audio.openFromFile(audioPath);
        if (hasAudio) audio.setVolume(100.f);

        const float duration = static_cast<float>(frames.size()) / fps;
        const float fadeDuration = std::min(.5f, duration / 2.f);
        std::size_t loaded = 0;
        float previousTime = 0.f;
        window_.setMouseCursorVisible(false);
        window_.clear(sf::Color::Black);
        imageFit(frame, 0, 0, W, H);
        window_.display();
        sf::Clock timer;
        if (hasAudio) audio.play();

        bool skip = false;
        while (window_.isOpen() && !skip) {
            while (auto event = window_.pollEvent()) {
                if (event->is<sf::Event::Closed>()) window_.close();
                else if (auto* resized = event->getIf<sf::Event::Resized>()) ajustarViewport(resized->size);
                else if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Enter)
                        skip = true;
                }
            }
            if (!window_.isOpen() || skip) break;
            float time = timer.getElapsedTime().asSeconds();
            // O audio serve de referencia enquanto estiver em reproducao.
            if (hasAudio && audio.getStatus() == sf::SoundSource::Status::Playing)
                time = audio.getPlayingOffset().asSeconds();
            time = std::max(previousTime, time);
            previousTime = time;
            if (time >= duration || timer.getElapsedTime().asSeconds() >= duration + 1.f) break;

            const auto index = std::min(frames.size() - 1, static_cast<std::size_t>(time * fps));
            if (index != loaded) {
                if (!frame.loadFromFile(frames[index])) break;
                frame.setSmooth(true);
                loaded = index;
            }
            const float opacity = std::clamp((duration - time) / fadeDuration, 0.f, 1.f);
            if (hasAudio) audio.setVolume(100.f * opacity);
            window_.clear(sf::Color::Black);
            imageFit(frame, 0, 0, W, H);
            box(0, 0, W, H, sf::Color(0, 0, 0, static_cast<std::uint8_t>(255.f * (1.f - opacity))));
            window_.display();
        }
        audio.stop();
        if (window_.isOpen()) window_.setMouseCursorVisible(true);
        return true;
    }

    void loadAudio() {
        namespace fs = std::filesystem;
        menuMusic_.stop();
        musicReady_ = false;
        playlist_.clear();
        const fs::path folder("assets/audio/music");
        std::cerr << "Radio: pasta " << fs::absolute(folder) << '\n';
        std::error_code error;
        if (fs::is_directory(folder, error)) {
            for (fs::directory_iterator it(folder, error), end;
                 !error && it != end; it.increment(error)) {
                std::error_code fileError;
                if (!it->is_regular_file(fileError)) continue;
                auto ext = it->path().extension().string();
                for (char& c : ext) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
                if (ext == ".mp3" || ext == ".ogg" || ext == ".wav" || ext == ".flac")
                    playlist_.push_back({it->path()});
            }
        }
        std::sort(playlist_.begin(), playlist_.end(), [](const auto& a, const auto& b) {
            return a.path < b.path;
        });
        // Configuracao opcional: arquivo;inicio em segundos;duracao em segundos.
        std::ifstream config(folder / "playlist.txt");
        std::string row;
        while (std::getline(config, row)) {
            if (!row.empty() && row.back() == '\r') row.pop_back();
            std::istringstream fields(row);
            std::string filename, start, duration;
            if (!std::getline(fields, filename, ';') ||
                !std::getline(fields, start, ';') || !std::getline(fields, duration)) continue;
            try {
                float first = std::stof(start), length = std::stof(duration);
                if (!std::isfinite(first) || !std::isfinite(length) || first < 0 || length < 0) continue;
                for (auto& track : playlist_) if (track.path.filename().string() == filename) {
                    track.start = first; track.duration = length;
                }
            } catch (const std::exception&) {
                std::cerr << "Configuracao de musica invalida: " << row << '\n';
            }
        }
        if (playlist_.empty()) {
            for (const auto* path : {"assets/audio/menu.mp3", "assets/audio/menu.ogg", "assets/audio/menu.wav", "assets/audio/menu.flac"}) {
                if (fs::is_regular_file(path, error)) playlist_.push_back({path});
            }
        }
        if (playlist_.empty()) {
            std::cerr << "Radio: adicione musicas em assets/audio/music.\n";
            return;
        }
        playMusic(0, 1);
    }
    void playMusic(std::size_t index, int direction) {
        menuMusic_.stop();
        musicReady_ = false;
        if (playlist_.empty()) return;
        const auto count = playlist_.size();
        for (std::size_t attempt = 0; attempt < count; ++attempt) {
            const auto& track = playlist_[index];
            if (menuMusic_.openFromFile(track.path)) {
                const float length = menuMusic_.getDuration().asSeconds();
                if (length > 0.f) {
                    const float start = track.start < length ? track.start : 0.f;
                    trackEnd_ = track.duration > 0.f ? std::min(length, start + track.duration) : length;
                    trackIndex_ = index;
                    musicReady_ = true;
                    trackLength_ = length;
                    musicLoop_ = count == 1 && start == 0.f && trackEnd_ >= length;
                    menuMusic_.setLooping(musicLoop_);
                    menuMusic_.setVolume(muted_ ? 0.f : musicVolume_);
                    menuMusic_.play();
                    if (start > 0.f) menuMusic_.setPlayingOffset(sf::seconds(start));
                    musicClock_.restart();
                    musicChecked_ = false;
                    musicNotice_ = 4.f;
                    std::cerr << "Radio: " << track.path << " | volume: "
                              << musicVolume_ << " | duracao: " << length << " s\n";
                    return;
                }
            }
            std::cerr << "Falha ao carregar: " << track.path << '\n';
            index = (index + (direction > 0 ? 1 : count - 1)) % count;
        }
        std::cerr << "Radio: nenhuma faixa valida.\n";
    }
    void changeMusic(int direction) {
        if (playlist_.empty()) { loadAudio(); return; }
        const auto count = playlist_.size();
        playMusic((trackIndex_ + (direction > 0 ? 1 : count - 1)) % count, direction);
    }
    void updateMusic(float dt) {
        musicNotice_ = std::max(0.f, musicNotice_ - dt);
        if (!musicReady_) return;
        const auto state = menuMusic_.getStatus();
        const float offset = menuMusic_.getPlayingOffset().asSeconds();
        const float elapsed = musicClock_.getElapsedTime().asSeconds();
        if (!musicChecked_ && elapsed >= 1.f) {
            musicChecked_ = true;
            std::cerr << "Radio: "
                      << (state == sf::SoundSource::Status::Playing ? "reproduzindo" : "nao reproduzindo")
                      << " | posicao: " << offset << " s\n";
        }
        if (state == sf::SoundSource::Status::Stopped && elapsed >= 1.f) {
            // Evita reabrir continuamente uma faixa que falhou ao iniciar.
            const auto& track = playlist_[trackIndex_];
            const float start = track.start < trackLength_ ? track.start : 0.f;
            if (!musicLoop_ && elapsed >= trackEnd_ - start - .5f) {
                changeMusic(1);
            } else {
                musicReady_ = false;
                std::cerr << "Radio: reproducao interrompida. Pressione N para tentar novamente.\n";
            }
        } else if (!musicLoop_ && state == sf::SoundSource::Status::Playing && offset >= trackEnd_) {
            changeMusic(1);
        }
    }
    void adjustMusicVolume(float step) {
        musicVolume_ = std::clamp(musicVolume_ + step, 0.f, 100.f);
        if (musicReady_) menuMusic_.setVolume(muted_ ? 0.f : musicVolume_);
        musicNotice_ = 4.f;
    }
    void toggleRaceAudio() {
        muted_ = !muted_;
        if (!muted_ && !musicReady_) loadAudio();
        if (musicReady_) menuMusic_.setVolume(muted_ ? 0.f : musicVolume_);
        musicNotice_ = 4.f;
        status_ = muted_ ? "RADIO SILENCIADA" : "RADIO ATIVADA";
    }
    void drawMusicNotice() {
        if (!musicReady_ || musicNotice_ <= 0.f) return;
        rounded(1390, 895, 480, 115, 18, sf::Color(15, 29, 36, 245));
        label("MERCEDES RADIO", 1410, 908, 17, TEAL, true);
        label(shortText(playlist_[trackIndex_].path.stem().string(), 34), 1410, 938, 19, WHITE, true);
        label(muted_ ? "MUDO / M para ativar" : "N / B - faixa   F7 / F8 - volume " + std::to_string(static_cast<int>(musicVolume_)) + "%", 1410, 975, 15, SOFT);
    }
    void openRace(const Corrida& gp,const std::map<std::string,int>& grid) {
        raceEntries_.clear();
        auto circuit=gp.getCircuito(); raceCircuit_=circuit.getNome(); raceLaps_=gp.getQtdVoltas();
        raceCountry_=circuit.getPais();
        raceWeather_=climate(gp.getClima());
        const auto ranking=championship_.calcularClassificacao();
        int index=0;
        for(const auto& result:gp.getResultados()) {
            const auto& pilot=result.getPiloto();
            std::string team;
            for(const auto& row:ranking.pilotos) if(row.id==pilot.getId()) {team=row.equipe;break;}
            auto it=grid.find(pilot.getId());
            auto code=driverCode(pilot.getId());
            if(code.empty()) code=pilot.getId();
            for(char& c:code) if(c>='a'&&c<='z') c=static_cast<char>(c-'a'+'A');
            raceEntries_.push_back({pilot.getId(),pilot.getNome(),team,code,
                it==grid.end()?index:it->second,result.getColocacao(),result.getVoltasConcluidas(),
                result.getPontos(),result.getCompletouCorrida(),result.getDesclassificado(),result.getTempo()});
            ++index;
        }
        std::stable_sort(raceEntries_.begin(),raceEntries_.end(),[](const RaceEntry& a,const RaceEntry& b){
            if(a.disqualified!=b.disqualified) return !a.disqualified;
            if(a.finished!=b.finished) return a.finished;
            if(a.position>0&&b.position>0) return a.position<b.position;
            if(a.laps!=b.laps) return a.laps>b.laps;
            return a.time<b.time;
        });
        if(raceEntries_.empty()) return;
        prepareRaceMedia();
        raceOpen_=true;
        raceSkipped_=false;
        raceClock_.restart();
        std::error_code audioError;
        if (std::filesystem::is_regular_file("assets/videos/race/audio.ogg",audioError) &&
            raceAudio_.openFromFile("assets/videos/race/audio.ogg")) {
            raceAudio_.setVolume(raceMuted_ ? 0.f : 85.f);
            raceAudio_.play();
        }
    }
    void prepareRaceMedia() {
        namespace fs=std::filesystem;
        raceAudio_.stop();
        raceMuted_=muted_;
        resumeRadio_=menuMusic_.getStatus()==sf::SoundSource::Status::Playing;
        if (resumeRadio_) menuMusic_.pause();
        raceFrames_.clear();
        raceFrameIndex_=std::numeric_limits<std::size_t>::max();
        std::error_code error;
        for (fs::directory_iterator it("assets/videos/race/frames",error),end;
             !error && it!=end; it.increment(error)) {
            const auto name=it->path().filename().string();
            if (name.rfind("frame_",0)==0 && it->path().extension()==".jpg")
                raceFrames_.push_back(it->path());
        }
        std::sort(raceFrames_.begin(),raceFrames_.end());
        if (!raceFrames_.empty() && raceFrame_.loadFromFile(raceFrames_.front())) {
            raceFrame_.setSmooth(true);
            raceFrameIndex_=0;
        }
    }
    void toggleEngineAudio() {
        raceMuted_=!raceMuted_;
        raceAudio_.setVolume(raceMuted_?0.f:85.f);
    }
    void closeRace() {
        raceAudio_.stop();
        raceOpen_=false;
        if (resumeRadio_) menuMusic_.play();
        resumeRadio_=false;
    }
    void drawRaceVideo(float seconds) {
        box(0,0,W,H,BLACK);
        if (!raceFrames_.empty()) {
            const auto index=std::min(raceFrames_.size()-1,
                static_cast<std::size_t>(seconds*30.f));
            if (index!=raceFrameIndex_ && raceFrame_.loadFromFile(raceFrames_[index])) {
                raceFrame_.setSmooth(true);
                raceFrameIndex_=index;
            }
        }
        if (raceFrameIndex_!=std::numeric_limits<std::size_t>::max()) {
            imageCover(raceFrame_,0,0,W,H);
        } else {
            const auto bg=backgrounds_.find("race");
            if (bg!=backgrounds_.end())
                if (const auto* texture=assets_.fundo(bg->second))
                    imageCover(*texture,0,0,W,H);
        }
        box(0,0,W,H,sf::Color(5,9,14,38));
    }
    void raceGlass(float x,float y,float w,float h) {
        rounded(x,y,w,h,22,sf::Color(8,13,19,218),sf::Color(220,232,239,55));
    }
    void racePortrait(const RaceEntry& entry,float x,float y,float w,float h,float reveal) {
        const auto code=driverCode(entry.id);
        const sf::Texture* photo=code.empty()?nullptr:assets_.piloto(code);
        if (!photo && entry.id=="63" && portraitsOk_[0]) photo=&portraits_[0];
        if (!photo && entry.id=="12" && portraitsOk_[1]) photo=&portraits_[1];
        if (!photo || reveal<=0.f) return;
        const auto size=photo->getSize();
        if (!size.x || !size.y) return;
        int ch=std::max(1,static_cast<int>(size.y*.48f));
        int cw=std::max(1,static_cast<int>(ch*w/h));
        if (cw>static_cast<int>(size.x)) {
            cw=static_cast<int>(size.x);
            ch=std::max(1,static_cast<int>(cw*h/w));
        }
        const float scale=std::min(w/cw,h/ch);
        const float shift=(1.f-reveal)*h*.55f;
        const int visible=std::clamp(static_cast<int>((h-shift)/scale),1,ch);
        sf::Sprite sprite(*photo);
        sprite.setTextureRect(sf::IntRect({(static_cast<int>(size.x)-cw)/2,0},{cw,visible}));
        sprite.setScale({scale,scale});
        sprite.setPosition({x+(w-cw*scale)/2.f,y+shift});
        sprite.setColor(sf::Color(255,255,255,static_cast<std::uint8_t>(255.f*reveal)));
        window_.draw(sprite);
    }
    struct LiveRaceRow { std::size_t index; float rank; };
    std::vector<LiveRaceRow> raceOrder(float t) const {
        std::vector<LiveRaceRow> rows;
        const float ease=t*t*(3.f-2.f*t);
        for (std::size_t i=0;i<raceEntries_.size();++i) {
            const float initial=static_cast<float>(raceEntries_[i].grid);
            rows.push_back({i,initial+(static_cast<float>(i)-initial)*ease});
        }
        std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.rank<b.rank;});
        return rows;
    }
    std::string racePosition(const RaceEntry& entry,std::size_t rank,bool done) const {
        if (!done) return "P"+std::to_string(rank+1);
        if (entry.disqualified) return "DSQ";
        if (!entry.finished) return "DNF";
        return "P"+std::to_string(entry.position);
    }
    void racePilotPanel(const std::string& id,const std::vector<LiveRaceRow>& rows,
                        float x,bool right,float seconds,bool done) {
        constexpr float y=856.f,w=548.f,h=194.f;
        for (std::size_t i=0;i<rows.size();++i) {
            const auto& entry=raceEntries_[rows[i].index];
            if (entry.id!=id) continue;
            raceGlass(x,y,w,h);
            const float portraitX=right?x+w-170.f:x+12.f;
            const float textX=right?x+24.f:x+192.f;
            const float a=done?1.f:std::clamp((seconds-(right?.13f:0.f))/.8f,0.f,1.f);
            racePortrait(entry,portraitX,y+8.f,158.f,h-16.f,1.f-std::pow(1.f-a,3.f));
            label(entry.name,textX,y+18.f,26,WHITE,true);
            label("MERCEDES  /  #"+entry.id,textX,y+57.f,17,TEAL,true);
            label(racePosition(entry,i,done),textX,y+91.f,48,WHITE,true);
            if (done) label(std::to_string(entry.points)+" PTS",textX+130.f,y+112.f,22,SOFT,true);
            else softText("REPLAY",textX+130.f,y+112.f,19);
            flag(driverCountry(driverCode(entry.id)),textX+270.f,y+59.f,28.f);
            return;
        }
    }
    void raceControl() {
        actions_.clear();
        const float seconds=raceSkipped_?5.f:std::min(5.f,raceClock_.getElapsedTime().asSeconds());
        const float t=seconds/5.f;
        const bool done=t>=1.f;
        if (done && raceAudio_.getStatus()!=sf::SoundSource::Status::Stopped) raceAudio_.stop();
        drawRaceVideo(seconds);
        const auto rows=raceOrder(t);

        // Placar lateral compacto: o centro permanece livre para o video.
        raceGlass(28,28,354,804);
        label("RACE CONTROL",48,43,25,WHITE,true);
        label(shortText(raceCircuit_,20),48,81,21,TEAL,true);
        const int lap=done?raceLaps_:std::min(raceLaps_,1+static_cast<int>(t*raceLaps_));
        label("VOLTA "+std::to_string(lap)+" / "+std::to_string(raceLaps_),48,116,20,WHITE,true);
        progress(48,151,314,t);
        softText("POS       PILOTO",48,173,15);
        softText(done?"PTS":"ORDEM",296,173,15);
        for (std::size_t i=0;i<rows.size() && i<22;++i) {
            const auto& entry=raceEntries_[rows[i].index];
            const float y=205.f+i*27.5f;
            if (entry.team=="Mercedes") rounded(39,y-2,332,26,6,sf::Color(0,181,164,65));
            label(racePosition(entry,i,done),48,y,16,WHITE,true);
            box(101,y+3,3,18,teamColor(entry.team));
            badge(entry.team,113,y,21);
            label(entry.code,147,y,17,WHITE,true);
            if (done) label(std::to_string(entry.points),308,y,17,WHITE,true);
            else if (i==0) label("LIDER",285,y,15,TEAL,true);
        }

        raceGlass(1520,28,372,238);
        label("GRAND PRIX",1543,45,25,WHITE,true);
        flag(raceCountry_,1831,42,36);
        softText("CLIMA",1543,94,15);
        label(raceWeather_,1543,117,22,WHITE,true);
        softText(done?"RESULTADO OFICIAL":"REPLAY ILUSTRATIVO",1543,170,16);
        progress(1543,208,326,t);
        label(std::to_string(static_cast<int>(t*100.f))+"%",1543,222,15,SOFT);

        // Tracado original do GP, sem marcadores ou trajetorias artificiais.
        raceGlass(1520,284,372,270);
        label("CIRCUITO",1543,301,21,WHITE,true);
        drawCircuit(raceCircuit_,1550,350,310,178);

        racePilotPanel("63",rows,28,false,seconds,done);
        racePilotPanel("12",rows,1344,true,seconds,done);
        raceGlass(720,944,480,106);
        button(done?"VOLTAR AO GP":"PULAR REPLAY",738,970,262,55,
               [this,done]{if(done) closeRace();else {raceSkipped_=true;raceAudio_.stop();}},true);
        button(raceMuted_?"SOM OFF":"SOM ON",1012,970,170,55,[this]{toggleEngineAudio();});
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
            collectStaffIds();driverIndex_=0;calendarPage_=-1;
            staffSelected_=0;staffTarget_=0;staffSlide_=1.f;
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
    // Os vertices percorrem o contorno em ordem, sem diagonais cruzadas.
    void rounded(float x,float y,float w,float h,float r,sf::Color col,sf::Color outline=sf::Color::Transparent) {
        if(w<=0.f || h<=0.f) return;
        r=std::clamp(r,0.f,std::min(w,h)/2.f);
        if(r<1.f) {box(x,y,w,h,col);return;}
        constexpr int steps=8;
        sf::ConvexShape shape(4*(steps+1));
        const std::array<sf::Vector2f,4> centers={{{x+w-r,y+r},{x+w-r,y+h-r},
            {x+r,y+h-r},{x+r,y+r}}};
        for(int corner=0;corner<4;++corner) for(int j=0;j<=steps;++j) {
            const float angle=(-90.f+90.f*corner+90.f*j/steps)*PI/180.f;
            shape.setPoint(corner*(steps+1)+j,{centers[corner].x+r*std::cos(angle),
                centers[corner].y+r*std::sin(angle)});
        }
        shape.setFillColor(col);
        shape.setOutlineColor(outline);shape.setOutlineThickness(outline.a ? 1.f : 0.f);
        window_.draw(shape);
    }
    void card(float x,float y,float w,float h,sf::Color fill=sf::Color(24,25,34,218)) {
        if(w<=4.f || h<=4.f) return;
        const float r=std::min(14.f,std::min(w,h)/4.f);
        // Borda discreta e superficie escura para destacar o conteudo.
        rounded(x,y,w,h,r,sf::Color(fill.r,fill.g,fill.b,std::max(fill.a,static_cast<std::uint8_t>(220))),
                sf::Color(125,145,155,55));
    }
    void tinyLabel(const std::string& str,float x,float y) {label(str,x,y,13,SOFT,true);}
    void chrome() {
        // O fundo permanece livre de linhas decorativas.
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
        card(4,4,282,H-8,sf::Color(17,18,26));
        box(289,0,1,H,BORDER);
        // Utiliza o emblema local da equipe.
        if (const auto* logo = assets_.carregar("teams/mercedes_petronas.png")) {
            box(12,8,266,85,sf::Color(225,230,233,245));
            imageFit(*logo,18,9,254,84);
        } else {
            badge("Mercedes",18,13,78);
            label("MERCEDES",104,21,23,WHITE,true);
            label("PETRONAS / F1 MANAGER",104,55,11,TEAL,true);
        }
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
            if(active||hover)rounded(12,y,265,55,9,active?sf::Color(22,77,73):sf::Color(45,46,57));
    
            showIcon(i,30,y+12,30,active?TEAL:sf::Color(173,197,198));
            sf::Text navText(body_,names[i],22);
            if (active) navText.setStyle(sf::Text::Bold);
            while (navText.getLocalBounds().size.x > 158.f && navText.getCharacterSize() > 14)
                navText.setCharacterSize(navText.getCharacterSize()-1);
            navText.setPosition({78.f,y+12.f});
            navText.setFillColor(active?WHITE:SOFT);
            window_.draw(navText);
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
        card(300,5,W-310,93,sf::Color(20,21,30));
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

    }
    void photoPanel(std::size_t index,float x,float y,float w,float h) {
        if(index<2&&portraitsOk_[index])imageCover(portraits_[index],x,y,w,h);
        else {rounded(x,y,w,h,10,sf::Color(36,37,41));label("PILOTO",x+20,y+h/2,18,WHITE,true);}
    }
    void driverTile(const Piloto& p,std::size_t index,float x,float y) {
        card(x,y,480,346,sf::Color(31,32,36));
        photoPanel(index,x+234,y+4,241,338);
        box(x+222,y+4,9,338,sf::Color(30,31,35,190));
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
    void homeNavigation() {
        box(0,982,W,98,sf::Color(23,24,34,248));
        const std::array<const char*,11> names={"Inicio","Calendario","Corridas","Garagem","Pilotos","Equipe","Financas","Classificacao","Estatisticas","Mercado","Relatorios"};
        const auto mouse=window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
        for(std::size_t i=0;i<names.size();++i){
            const float x=18.f+i*171.f;
            const sf::FloatRect area({x,987.f},{166.f,85.f});
            const bool active=i==0, hover=area.contains(mouse);
            if(active||hover) rounded(x,987,166,85,5,active?sf::Color(0,83,77):sf::Color(38,48,57));
            showIcon(i,x+67,997,30,active?TEAL:WHITE);
            sf::Text navText(body_,names[i],22);
            if (active) navText.setStyle(sf::Text::Bold);
            while (navText.getLocalBounds().size.x > 154.f && navText.getCharacterSize() > 14)
                navText.setCharacterSize(navText.getCharacterSize()-1);
            const auto bounds=navText.getLocalBounds();
            navText.setPosition({x+(166.f-bounds.size.x)/2.f-bounds.position.x,1040.f});
            navText.setFillColor(WHITE);
            window_.draw(navText);
            actions_.push_back({area,[this,i]{changePage(static_cast<Page>(i));}});
        }
    }
    void home() {
        const auto pilots=championship_.getMercedes().listarPilotos();
        const auto ranking=championship_.calcularClassificacao();
        const auto& finance=championship_.getMercedes().getFinanceiro();
        box(0,0,W,80,sf::Color(19,21,29,225));
        showIcon(0,30,24,30,WHITE); label("INICIO",76,20,32,WHITE,true);
        label("MERCEDES-AMG PETRONAS / 2026",340,26,23,SOFT,true);
        button("SALVAR",1240,17,150,48,[this]{save();});
        button("CARREGAR",1400,17,170,48,[this]{dialog_=Dialog::Load;});
        button("CONTINUAR  >>",1580,17,310,48,[this]{changePage(Page::Race);},true);
        card(30,100,575,400);
        if (const auto* logo = assets_.carregar("teams/mercedes_petronas.png")) {
            box(48,119,539,176,sf::Color(225,230,233,245));
            imageFit(*logo,65,130,505,154);
        } else {
            badge("Mercedes",48,122,156);
            label("MERCEDES",219,155,40,WHITE,true);
            label("AMG PETRONAS",219,212,27,TEAL,true);
        }
        tinyLabel("TEMPORADA 2026",60,310);
        label("Etapa "+std::to_string(championship_.getEtapaAtual()+1)+" / "+std::to_string(championship_.quantidadeEtapas()),60,345,28,WHITE,true);
        button("GESTAO DA EQUIPE",55,435,525,46,[this]{changePage(Page::Team);});
        for(std::size_t i=0;i<2&&i<pilots.size();++i){
            const float x=625+i*325.f;
            card(x,100,305,400); driverCard(*pilots[i],"Mercedes",x+2,102,301,396);
            actions_.push_back({sf::FloatRect({x,100.f},{305.f,400.f}),[this,i]{driverIndex_=i;changePage(Page::Drivers);}});
        }
        card(30,520,575,440); label("CONSTRUTORES",50,540,25,WHITE,true);
        for(std::size_t i=0;i<9&&i<ranking.equipes.size();++i){
            const auto& r=ranking.equipes[i];const float y=585+i*35.f;
            const bool hover=sf::FloatRect({43.f,y},{549.f,33.f}).contains(window_.mapPixelToCoords(sf::Mouse::getPosition(window_)));
            if(hover || r.equipe=="Mercedes") rounded(43,y,549,33,4,hover?sf::Color(54,64,77):sf::Color(20,68,65));
            label(std::to_string(i+1),53,y+4,17,SOFT);badge(r.equipe,87,y,32);
            label(shortText(r.equipe,24),130,y+4,18,WHITE);label(std::to_string(r.pontos),540,y+4,18,WHITE,true);
            actions_.push_back({sf::FloatRect({43.f,y},{549.f,33.f}),[this,name=r.equipe]{selectedTeam_=name;}});
        }
        button("CLASSIFICACAO COMPLETA",50,910,535,38,[this]{changePage(Page::Standings);});
        card(625,520,630,440); label("PROXIMO GRANDE PREMIO",645,540,25,WHITE,true);
        if(const Corrida* gp=championship_.getCorridaAtual()){
            auto c=gp->getCircuito();circuitPhoto(c.getNome(),645,585,585,245);box(645,585,585,245,sf::Color(5,12,19,145));flag(c.getPais(),1160,590,65);
            label(shortText(c.getNome(),30),650,595,29,WHITE,true);
            softText(c.getPais()+" / "+gp->getData(),650,645,19);
            label(std::to_string(gp->getQtdVoltas())+" VOLTAS",650,720,33,TEAL,true);
            drawCircuit(c.getNome(),965,690,245,120);
            button("PREPARAR CORRIDA",650,895,580,48,[this]{changePage(Page::Race);},true);
        }else label("TEMPORADA ENCERRADA",650,640,26,WHITE,true);
        card(1275,100,615,500);label("PROXIMOS EVENTOS",1298,123,27,WHITE,true);
        for(std::size_t i=0;i<6&&championship_.getEtapaAtual()+i<championship_.quantidadeEtapas();++i){
            const auto& gp=championship_.getCorrida(championship_.getEtapaAtual()+i);auto c=gp.getCircuito();
            const float y=179+i*65.f;
            circuitPhoto(c.getNome(),1300,y+3,94,52);
            flag(c.getPais(),1405,y+10,35);
            label(shortText(c.getNome(),28),1452,y+3,20,WHITE,true);softText(gp.getData(),1452,y+29,15);
            line(1298,y+59,1865,y+59,1,BORDER);
            actions_.push_back({sf::FloatRect({1298.f,y},{565.f,59.f}),[this]{changePage(Page::Calendar);}});
        }
        card(1275,620,615,340);label("FINANCAS",1298,640,25,WHITE,true);
        tinyLabel("SALDO DISPONIVEL",1298,686);label(money(finance.getSaldo()),1298,710,34,WHITE,true);
        label("Receitas",1300,771,18,SOFT);label(money(finance.getReceitasTotais()),1515,771,22,TEAL,true);
        label("Despesas",1300,811,18,SOFT);label(money(finance.getDespesasTotais()),1515,811,22,sf::Color(235,115,115),true);
        button("CENTRAL FINANCEIRA",1298,895,568,48,[this]{changePage(Page::Finance);});
        homeNavigation();
    }
    // Datas do calendario do campeonato no formato AAAA-MM-DD.
    static int calendarPart(const std::string& date,std::size_t offset,int fallback) {
        try { return std::stoi(date.substr(offset,2)); }
        catch(const std::exception&) { return fallback; }
    }
    // Fotografias locais: os nomes correspondem aos arquivos do pacote de assets.
    void circuitPhoto(const std::string& name,float x,float y,float w,float h) {
        static const std::map<std::string,std::string> files={
            {"Albert Park","albert-park-circuit"},{"Shanghai","shanghai-international-circuit"},
            {"Suzuka","suzuka-circuit"},{"Miami","miami-international-autodrome"},
            {"Gilles Villeneuve","circuit-gilles-villeneuve"},{"Monaco","circuit-de-monaco"},
            {"Barcelona","circuit-de-barcelona-catalunya"},{"Red Bull Ring","red-bull-ring"},
            {"Silverstone","silverstone-circuit"},{"Spa-Francorchamps","spa-francorchamps"},
            {"Hungaroring","hungaroring"},{"Zandvoort","zandvoort-circuit"},{"Monza","monza-circuit"},
            {"Baku","baku-city-circuit"},{"Marina Bay","marina-bay-street-circuit"},
            {"COTA","circuit-of-the-americas"},{"Hermanos Rodriguez","autodromo-hermanos-rodriguez"},
            {"Interlagos","interlagos-circuit"},{"Las Vegas","las-vegas-street-circuit"},
            {"Lusail","lusail-international-circuit"},{"Yas Marina","yas-marina-circuit"},
            {"Madrid","madring"},{"Madring","madring"},{"Sepang","sepang-international-circuit"}
        };
        const auto it=files.find(name);
        if(it!=files.end()) {
            const auto path="circuit_photos/"+it->second+".jpg";
            if(std::filesystem::is_regular_file("assets/"+path))
                if(const auto* photo=assets_.carregar(path)) {imageCover(*photo,x,y,w,h);return;}
        }
        box(x,y,w,h,sf::Color(23,39,49));
        drawCircuit(name,x+w*.18f,y+h*.12f,w*.64f,h*.76f);
    }
    void calendar() {
        pageHeading("TEMPORADA / CARREIRA", "RACE CALENDAR", "Explore os circuitos e acompanhe os proximos Grandes Premios.");
        const auto total=championship_.quantidadeEtapas();
        const auto current=championship_.getEtapaAtual();
        std::size_t completed=0;
        for(std::size_t i=0;i<total;++i)
            if(championship_.getCorrida(i).getEstado()==EstadoCorrida::FINALIZADA) ++completed;
        if(!total) {label("SEM EVENTOS",340,300,30,WHITE,true);return;}
        if(calendarPage_<0) calendarPage_=static_cast<int>(std::min(current,total-1));
        calendarPage_=std::clamp(calendarPage_,0,static_cast<int>(total-1));
        const auto selected=static_cast<std::size_t>(calendarPage_);
        const auto& gp=championship_.getCorrida(selected);
        auto c=gp.getCircuito();
        const bool finished=gp.getEstado()==EstadoCorrida::FINALIZADA;
        const bool active=selected==current&&!finished;
        card(320,275,1125,390,sf::Color(13,22,30));
        circuitPhoto(c.getNome(),326,281,1113,378);
        for(int i=0;i<48;++i) {
            const float t=static_cast<float>(i)/47.f;
            box(326,281+i*378.f/48.f,1113,378.f/48.f+1.f,sf::Color(5,12,19,static_cast<std::uint8_t>(55+185*t)));
        }
        rounded(350,303,220,38,12,sf::Color(8,22,27,225));
        label(active?"UP NEXT":finished?"GP CONCLUIDO":"ROUND "+std::to_string(selected+1),365,311,17,TEAL,true);
        flag(c.getPais(),1340,301,65);
        label(shortText(c.getNome(),35),352,470,45,WHITE,true);
        label(c.getPais()+"  /  "+gp.getData(),355,536,23,WHITE);
        label(std::to_string(gp.getQtdVoltas())+" VOLTAS",355,581,25,TEAL,true);
        button(active?"PREPARAR GP":"IR PARA PROXIMO GP",1000,590,405,48,[this]{
            if(static_cast<std::size_t>(calendarPage_)==championship_.getEtapaAtual()) changePage(Page::Race);
            else calendarPage_=-1;
        },true,!seasonRunning_&&!championship_.temporadaFinalizada());
        card(1465,275,410,390,sf::Color(15,24,34,235));
        label("TEMPORADA",1487,298,22,WHITE,true);
        label(std::to_string(completed)+" / "+std::to_string(total),1487,337,36,TEAL,true);
        progress(1487,395,365,static_cast<float>(completed)/total);
        drawCircuit(c.getNome(),1490,420,360,145);
        button(seasonRunning_?"PARAR SIMULACAO":"SIMULAR TEMPORADA",1485,590,370,48,[this]{
            seasonRunning_=!seasonRunning_;seasonDelay_=0.f;
            status_=seasonRunning_?"SIMULANDO TEMPORADA":"SIMULACAO PAUSADA";
        },true,seasonRunning_||!championship_.temporadaFinalizada());
        label("EVENTOS DA TEMPORADA",322,686,26,WHITE,true);
        button("<",1660,680,95,44,[this]{calendarPage_=std::max(0,calendarPage_-4);},false,!seasonRunning_&&selected>0);
        button(">",1770,680,105,44,[this,total]{calendarPage_=std::min(static_cast<int>(total-1),calendarPage_+4);},false,!seasonRunning_&&selected+1<total);
        const auto start=std::min(selected,total>4?total-4:std::size_t(0));
        for(std::size_t i=0;i<4&&start+i<total;++i) {
            const auto idx=start+i;const auto& event=championship_.getCorrida(idx);auto circuit=event.getCircuito();
            const float x=320+i*393.f;
            const bool done=event.getEstado()==EstadoCorrida::FINALIZADA;
            rounded(x,740,375,210,16,sf::Color(17,27,35),idx==selected?TEAL:sf::Color(90,105,115,90));
            circuitPhoto(circuit.getNome(),x+7,747,361,100);
            box(x+7,747,361,100,sf::Color(0,0,0,35));
            flag(circuit.getPais(),x+316,756,38);
            label("ROUND "+std::to_string(idx+1),x+14,857,14,TEAL,true);
            label(shortText(circuit.getNome(),24),x+14,880,21,WHITE,true);
            label(event.getData(),x+14,916,16,SOFT);
            label(done?"FINALIZADO":idx==current?"UP NEXT":"GP",x+237,916,14,done||idx==current?TEAL:SOFT,true);
            if(!seasonRunning_) actions_.push_back({sf::FloatRect({x,740.f},{375.f,210.f}),[this,idx]{calendarPage_=static_cast<int>(idx);}});
        }
        button("PROXIMO GP",320,964,260,42,[this]{calendarPage_=-1;},false,!seasonRunning_);
        button("CENTRAL DE CORRIDAS",595,964,340,42,[this]{changePage(Page::Race);},false,!seasonRunning_&&!championship_.temporadaFinalizada());
        button("CLASSIFICACAO",950,964,280,42,[this]{changePage(Page::Standings);},false,!seasonRunning_);
    }
    void race() {
        pageHeading("CENTRO ESPORTIVO / BOX", "CENTRAL DE CORRIDAS", "Prepare a estrategia e acompanhe o proximo Grande Premio.");
        const Corrida* gp=championship_.getCorridaAtual();
        if(!gp){card(319,287,1558,664);label("TEMPORADA ENCERRADA",360,329,39,WHITE,true);return;}
        auto c=gp->getCircuito();
        const bool pending=gp->getEstado()==EstadoCorrida::NAO_INICIADA;
        const auto pilots=championship_.getMercedes().listarPilotos();
        if(!pilots.empty()) driverIndex_=std::min(driverIndex_,pilots.size()-1);
        pitLap_=std::clamp(pitLap_,1,std::max(1,gp->getQtdVoltas()-1));
        // Hero fotografico do circuito e dados reais da etapa.
        card(319,278,947,490,sf::Color(14,28,36));
        circuitPhoto(c.getNome(),331,290,923,310);
        for(int i=0;i<30;++i) {
            const float t=static_cast<float>(i)/29.f;
            box(331,290+i*310.f/30.f,923,310.f/30.f+1.f,sf::Color(7,13,20,static_cast<std::uint8_t>(35+185*t)));
        }
        label("ROUND "+std::to_string(championship_.getEtapaAtual()+1)+"  /  "+(pending?"PROXIMO GP":"GP CONCLUIDO"),353,310,17,TEAL,true);
        flag(c.getPais(),1165,310,60);
        label(shortText(c.getNome(),31),350,435,43,WHITE,true);
        label(c.getPais()+"  /  "+gp->getData(),353,492,21,WHITE);
        label("VOLTA(S)",355,628,16,SOFT,true);
        label(std::to_string(gp->getQtdVoltas()),355,653,40,WHITE,true);
        label("CLIMA",570,628,16,SOFT,true);
        label(climate(gp->getClima()),570,660,25,WHITE,true);
        drawCircuit(c.getNome(),925,615,290,135);
        card(319,784,947,214,sf::Color(14,28,36));
        label("PILOTOS MERCEDES",340,802,21,WHITE,true);
        for(std::size_t i=0;i<2 && i<pilots.size();++i) {
            const float x=337+i*456.f;
            rounded(x,843,442,140,14,driverIndex_==i?sf::Color(18,65,62):sf::Color(25,36,46),sf::Color(255,255,255,35));
            const auto code=driverCode(pilots[i]->getId());
            const sf::Texture* portrait=code.empty()?nullptr:assets_.piloto(code);
            if(!portrait && pilots[i]->getId()=="63" && portraitsOk_[0]) portrait=&portraits_[0];
            if(!portrait && pilots[i]->getId()=="12" && portraitsOk_[1]) portrait=&portraits_[1];
            if(portrait) imageFit(*portrait,x+8,847,125,132);
            label(shortText(pilots[i]->getNome(),23),x+140,861,23,WHITE,true);
            label("#"+pilots[i]->getId()+"  /  MERCEDES",x+140,900,16,TEAL,true);
            button(driverIndex_==i?"SELECIONADO":"SELECIONAR",x+140,934,280,36,[this,i]{driverIndex_=i;},driverIndex_==i);
        }
        // Estrategia separada da fotografia para reduzir a densidade de informacoes.
        card(1282,278,595,720,sf::Color(14,28,36));
        label("ESTRATEGIA DE CORRIDA",1305,300,26,WHITE,true);
        if(!pilots.empty()) softText(shortText(pilots[driverIndex_]->getNome(),30),1307,345,19);
        const std::array<const char*,5> tireNames={"MACIO","MEDIO","DURO","INTERM.","CHUVA"};
        const std::array<sf::Color,5> tireColors={sf::Color(231,62,68),GOLD,WHITE,TEAL,sf::Color(75,137,235)};
        auto compounds=[&](float y,int selected,bool start) {
            for(int i=0;i<5;++i) {
                const float x=1306.f+(i%3)*180.f, yy=y+(i/3)*49.f;
                button(tireNames[i],x,yy,169,42,[this,i,start]{if(start)tireStart_=i+1;else tireEnd_=i+1;},selected==i+1,pending);
                box(x+10,yy+9,3,24,tireColors[i]);
            }
        };
        tinyLabel("01  /  COMPOSTO DE LARGADA",1306,388);
        compounds(415,tireStart_,true);
        tinyLabel("02  /  COMPOSTO APOS A PARADA",1306,524);
        compounds(551,tireEnd_,false);
        tinyLabel("03  /  VOLTA DA PARADA",1306,660);
        button("-",1306,689,74,46,[this]{pitLap_=std::max(1,pitLap_-1);},false,pending);
        label(std::to_string(pitLap_),1410,697,27,WHITE,true);
        button("+",1490,689,74,46,[this,gp]{pitLap_=std::min(std::max(1,gp->getQtdVoltas()-1),pitLap_+1);},false,pending);
        button("APLICAR ESTRATEGIA",1306,755,546,52,[this]{tires();},false,pending&&!pilots.empty());
        line(1306,828,1852,828,1.f,BORDER);
        button("SIMULAR ESTE GP",1306,849,546,62,[this]{simulate();},true,pending);
        button("AVANCAR ETAPA",1306,924,546,48,[this]{advance();},false,!pending);
    }
    void garage() {
        pageHeading("FABRICA / DESENVOLVIMENTO", "GARAGEM MERCEDES", "Componentes, conservacao e investimento da equipe.");
        const auto pilots = championship_.getMercedes().listarPilotos();
        if (pilots.empty()) return;
        driverIndex_ = std::min(driverIndex_, pilots.size()-1);
        const auto& p = *pilots[driverIndex_];
        const auto& car = p.getCarro();
        const double balance = championship_.getMercedes().getFinanceiro().getSaldo();
        card(320,278,740,670,sf::Color(15,33,40));
        badge("Mercedes",350,307,66);
        label(shortText(car.getModelo(),26),435,310,32,WHITE,true);
        tinyLabel("CENTRAL DE ENGENHARIA",437,358);
        for (std::size_t i=0; i<2 && i<pilots.size(); ++i)
            button(shortText(pilots[i]->getNome(),22),350+i*337.f,400,320,52,
                [this,i]{driverIndex_=i;},driverIndex_==i);
        tinyLabel("DESEMPENHO GERAL",350,486);
        label(fixed(car.calcularDesempenho(),1),350,515,52,TEAL,true);
        progress(350,595,680,static_cast<float>(car.calcularDesempenho()/100.));
        tinyLabel("CONSERVACAO",350,637);
        label(fixed(car.getCondicao(),1)+"%",350,667,42,WHITE,true);
        progress(350,737,680,static_cast<float>(car.getCondicao()/100.),car.getCondicao()<50?GOLD:TEAL);
        tinyLabel("SALDO DISPONIVEL",350,778);
        label(money(balance),350,803,26,WHITE,true);
        button("MANUTENCAO / R$ 100.000",350,871,680,52,[this]{maintain();},true,
            balance>=100000. && car.getCondicao()<100.);
        card(1080,278,799,670,sf::Color(16,32,40));
        label("DESENVOLVIMENTO DE PECAS",1107,306,26,TEAL,true);
        const std::array<const char*,4> names={"MOTOR","FREIOS","SUSPENSAO","CHASSI"};
        const std::array<const char*,4> keys={"motor","freio","suspensao","chassi"};
        const std::array<double,4> price={500000.,250000.,300000.,400000.};
        const std::array<double,4> quality={car.qualidadeMotor(),car.qualidadeFreio(),car.qualidadeSuspensao(),car.qualidadeChassi()};
        for (int i=0;i<4;++i) {
            const float y=367.f+i*140.f;
            rounded(1104,y,750,124,14,sf::Color(30,48,56,200));
            label(names[i],1121,y+10,23,WHITE,true);
            label(fixed(quality[i],1)+" / 100",1460,y+10,20,TEAL,true);
            progress(1122,y+50,710,static_cast<float>(quality[i]/100.));
            label(money(price[i]),1122,y+83,17,SOFT);
            button(quality[i]>=100.?"MAXIMO":"MELHORAR +2",1560,y+74,272,40,
                [this,i,keys,price]{improve(keys[i],price[i]);},false,balance>=price[i] && quality[i]<100.);
        }
    }
    void drivers() {
        pageHeading("RACE PERSONNEL / MERCEDES", "SALA DOS PILOTOS",
                    "Selecione uma carta para consultar e renovar o contrato.");
        const auto pilots = championship_.getMercedes().listarPilotos();
        if (pilots.empty()) return;
        const auto count = std::min<std::size_t>(2, pilots.size());
        driverIndex_ = std::min(driverIndex_, count - 1);
        for (std::size_t i = 0; i < count; ++i) {
            const float x = 320.f + i * 390.f;
            const bool selected = i == driverIndex_;
            card(x, 278, 374, 590);
            driverCard(*pilots[i], "Mercedes", x+8, 286, 358, 530);
            rounded(x+5, 283, 364, 536, 12, sf::Color::Transparent,
                    selected ? TEAL : sf::Color(170,190,200,80));
            button(selected ? "SELECIONADO" : "VER CONTRATO", x+8, 826, 358, 34,
                   [this,i]{ driverIndex_ = i; contractPanelSlide_ = 0.f; }, selected);
            actions_.push_back({sf::FloatRect({x+8,286.f},{358.f,530.f}),
                [this,i]{ driverIndex_ = i; contractPanelSlide_ = 0.f; }});
        }
        button("DEFINIR ESTRATEGIA", 320, 890, 764, 55,
               [this]{changePage(Page::Race);}, true);
        if (pilots.size() > count)
            tinyLabel("RESERVAS: " + std::to_string(pilots.size()-count), 324, 952);
        const float x = 1100.f + 22.f * (1.f-contractPanelSlide_) * (1.f-contractPanelSlide_);
        const auto& pilot = *pilots[driverIndex_];
        card(x,278,758,670,sf::Color(18,38,43));
        badge("Mercedes",x+24,300,62);
        label(shortText(pilot.getNome(),30),x+102,303,32,WHITE,true);
        tinyLabel("PILOTO TITULAR / OVR " + std::to_string(overall(pilot)),x+104,350);
        line(x+24,380,x+734,380,1,sf::Color(190,220,220,70));
        if (dialog_ == Dialog::Contrato) {
            actions_.clear();
            drawContractDialog(x);
            return;
        }
        const auto& c = pilot.getContrato();
        tinyLabel("CONTRATO ATUAL",x+26,402);
        tinyLabel("SALARIO MENSAL",x+26,445);
        label(money(c.getSalario()),x+26,468,34,WHITE,true);
        tinyLabel("DURACAO (UNIDADE DO CADASTRO)",x+26,532);
        label(std::to_string(c.getDuracao()),x+26,555,32,WHITE,true);
        tinyLabel("MULTA RESCISORIA",x+26,619);
        label(money(c.getRescisao()),x+26,642,32,WHITE,true);
        line(x+24,709,x+734,709,1,sf::Color(190,220,220,70));
        label(std::to_string(pilot.getPontos()),x+26,733,30,WHITE,true);
        tinyLabel("PONTOS",x+26,775);
        label(std::to_string(pilot.getVitorias()),x+260,733,30,WHITE,true);
        tinyLabel("VITORIAS",x+260,775);
        label(fixed(pilot.getHabilidade(),0),x+490,733,30,TEAL,true);
        tinyLabel("HABILIDADE",x+490,775);
        tinyLabel("CONSISTENCIA",x+26,811);
        progress(x+26,836,706,static_cast<float>(pilot.getConsistencia()/100.));
        button("RENOVAR CONTRATO",x+26,875,706,52,
               [this,id=pilot.getId()]{openContract(id);},true);
    }
    void turnStaffCard(int direction) {
        const auto staff = championship_.getMercedes().listarFuncionarios();
        if (staff.size() < 2 || staffSlide_ < 1.f) return;
        staffSelected_ = std::min(staffSelected_, staff.size()-1);
        staffTarget_ = direction > 0
            ? (staffSelected_ + 1) % staff.size()
            : (staffSelected_ + staff.size() - 1) % staff.size();
        staffSlideDirection_ = direction > 0 ? 1 : -1;
        staffSlide_ = 0.f;
    }

    void staffFlag(float x,float y,float size) {
        flag("Brasil",x,y,size);
    }

    void drawStaffCard(const Funcionario& person,float x,float y) {
        constexpr float w=420.f,h=560.f;
        // Slide em duas fases: a carta sai e a seguinte entra pelo lado oposto.
        const bool leaving=staffSlide_<.5f;
        const float phase=leaving?staffSlide_*2.f:(staffSlide_-.5f)*2.f;
        const float eased=phase*phase*(3.f-2.f*phase);
        const float displacement=leaving?-eased:1.f-eased;
        x+=staffSlideDirection_*58.f*displacement;
        card(x,y,w,h,sf::Color(16,35,40));
        if (const auto* bg = assets_.carregar("cards/backgrounds/mercedes.png"))
            imageCover(*bg,x+8,y+8,w-16,h-16);
        if (const auto* photo = assets_.carregar("staff/"+slug(person.getNome())+".png")) {
            imageFit(*photo,x+12,y+53,w-24,390);
        } else {
            disc(x+w/2.f,y+180,65,sf::Color(110,137,143));
            rounded(x+100,y+250,220,185,35,sf::Color(110,137,143));
        }
        cardEmblem("Mercedes",x+22,y+22,46);
        label("STAFF",x+294,y+34,25,WHITE,true);
        rounded(x+8,y+420,w-16,132,15,sf::Color(8,17,22,240));
        label(shortText(person.getNome(),24),x+24,y+434,27,WHITE,true);
        label(shortText(cargoStaff(person),28),x+24,y+480,21,TEAL);
        if (person.getNome()=="Kelvyn Caetano" || person.getNome()=="Pedro Henrique" ||
            person.getNome()=="Pedro Silva" || person.getNome()=="Gabriel Drummond") {
            staffFlag(x+24,y+512,29);
            label("BRASIL",x+64,y+513,16,SOFT,true);
        }
        rounded(x,y,w,h,18,sf::Color::Transparent,TEAL);
        const auto shade=static_cast<std::uint8_t>(155.f*std::abs(displacement));
        rounded(x+8,y+8,w-16,h-16,12,sf::Color(0,0,0,shade));
    }

    void team() {
        pageHeading("PEOPLE / OPERATIONS", "GESTAO DE EQUIPE", "Deslize entre as cartas para consultar os funcionarios da Mercedes.");
        const auto& mercedes = championship_.getMercedes();
        const auto staff = mercedes.listarFuncionarios();
        card(320,280,672,642,sf::Color(15,33,40,220));
        card(1010,280,858,642,sf::Color(15,33,40,220));
        if (staff.empty()) {
            staffSelected_=0;staffTarget_=0;staffSlide_=1.f;
            label("NENHUM FUNCIONARIO",348,335,24,SOFT,true);
            softText("Contrate funcionarios no mercado.",348,390,20);
        } else {
            if (staffSelected_ >= staff.size() || staffTarget_ >= staff.size()) {
                staffSelected_=0;staffTarget_=0;staffSlide_=1.f;
            }
            const auto& person = *staff[staffSelected_];
            const bool ready = staffSlide_ >= 1.f;
            drawStaffCard(person,446,296);
            button("<",340,548,82,58,[this]{turnStaffCard(-1);},false,ready&&staff.size()>1);
            button(">",890,548,82,58,[this]{turnStaffCard(1);},false,ready&&staff.size()>1);
            const std::string counter = (staffSelected_+1<10?"0":"")+std::to_string(staffSelected_+1)
                +" / "+(staff.size()<10?"0":"")+std::to_string(staff.size());
            label(counter,606,872,23,WHITE,true);
            label("DEPARTAMENTO TECNICO",1040,304,26,TEAL,true);
            label(shortText(person.getNome(),35),1040,355,32,WHITE,true);
            label(cargoStaff(person),1040,400,22,TEAL);
            const auto& contract = person.getContrato();
            tinyLabel("SALARIO MENSAL",1040,455);
            label(money(contract.getSalario()),1040,480,30,WHITE,true);
            tinyLabel("DURACAO (UNIDADE DO CADASTRO)",1040,545);
            label(std::to_string(contract.getDuracao()),1040,570,28,WHITE,true);
            tinyLabel("MULTA RESCISORIA",1440,545);
            label(money(contract.getRescisao()),1440,570,25,WHITE,true);
            tinyLabel("IMPACTO NO SISTEMA",1040,630);
            label(fixed(person.calcularImpacto(),1)+" / 5",1040,654,28,TEAL,true);
            tinyLabel("TEMPO DE SERVICO",1440,630);
            label(std::to_string(person.getTempoDeServico()),1440,654,28,WHITE,true);
        }
        tinyLabel("FOLHA SALARIAL MENSAL DA EQUIPE",1040,718);
        label(money(mercedes.folhaSalarialMensal()),1040,741,26,WHITE,true);
        button("PAGAR FOLHA",1040,810,240,66,[this]{pay();},true);
        button("MOTIVACAO",1295,810,250,66,[this]{meeting();});
        button("MERCADO",1560,810,278,66,[this]{changePage(Page::Market);});
    }
    void finance() {
        pageHeading("BUDGET / CONTROL", "CENTRO FINANCEIRO", "Orcamento, fluxo de caixa e historico da Mercedes.");
        const auto& f = championship_.getMercedes().getFinanceiro();
        const sf::Color green(86, 211, 149), red(245, 115, 125);
        const sf::Color panel(24, 29, 38, 224);
        const std::array<std::pair<const char*, double>, 4> values = {{{"SALDO DISPONIVEL", f.getSaldo()}, {"ORCAMENTO", f.getOrcamento()}, {"RECEITAS", f.getReceitasTotais()}, {"DESPESAS", f.getDespesasTotais()}}};
        for (std::size_t i = 0; i < values.size(); ++i) {
            const float x = 321.f + i * 393.f;
            card(x, 270, 375, 128, panel);
            const auto color = i == 2 ? green : i == 3 ? red : WHITE;
            label(values[i].first, x + 20, 286, 18, SOFT, true);
            label(money(values[i].second), x + 20, 325, 28, color, true);
        }
        const auto total = f.quantidadeTransacoes();
        // Reconstrucao do saldo a partir do caixa atual e das transacoes registradas.
        std::vector<double> balances(total + 1, f.getSaldo());
        std::vector<std::size_t> filtered;
        for (std::size_t i = total; i > 0; --i) {
            auto t = f.getTransacao(static_cast<int>(i - 1));
            const double value = t.getValor();
            balances[i - 1] = balances[i] - value;
            if (financeFilter_ == 0 || (financeFilter_ == 1 && value > 0) || (financeFilter_ == 2 && value < 0)) filtered.push_back(i - 1);
        }
        card(321, 416, 855, 354, panel);
        label("EVOLUCAO DO CAIXA", 345, 435, 25, WHITE, true);
        softText("Saldo apos cada movimentacao registrada", 345, 472, 16);
        const double low = *std::min_element(balances.begin(), balances.end());
        const double high = *std::max_element(balances.begin(), balances.end());
        const double pad = std::max(1.0, std::max(high - low, std::abs(high) * 0.02) * 0.1);
        const double bottom = low - pad, top = high + pad;
        constexpr float gx = 550.f, gy = 516.f, gw = 590.f, gh = 204.f;
        for (int i = 0; i <= 4; ++i) {
            const float y = gy + gh * i / 4.f;
            box(gx, y, gw, 1, sf::Color(100, 110, 125, 85));
            label(money(top - (top - bottom) * i / 4.0), 345, y - 11, 15, SOFT);
        }
        const auto py = [&](double v) { return gy + gh * static_cast<float>((top - v) / (top - bottom)); };
        if (total == 0) {
            disc(gx + gw / 2, py(balances.front()), 5, TEAL);
            softText("Nenhuma movimentacao registrada", 550, 733, 16);
        } else {
            for (std::size_t i = 1; i <= total; ++i) {
                const float x0 = gx + gw * static_cast<float>(i - 1) / total;
                const float x1 = gx + gw * static_cast<float>(i) / total;
                line(x0, py(balances[i - 1]), x1, py(balances[i]), 3, TEAL);
            }
            disc(gx + gw, py(balances.back()), 5, TEAL);
            tinyLabel("INICIO DO HISTORICO", gx, 735);
            tinyLabel("ATUAL", 1090, 735);
        }
        card(321, 788, 855, 190, panel);
        const double payroll = championship_.getMercedes().folhaSalarialMensal();
        const double net = f.getReceitasTotais() - f.getDespesasTotais();
        label("RESULTADO DO PERIODO", 345, 808, 18, SOFT, true);
        label(money(net), 345, 835, 30, net < 0 ? red : green, true);
        label("FOLHA MENSAL", 755, 808, 18, SOFT, true);
        label(money(payroll), 755, 835, 28, WHITE, true);
        label("Saldo apos uma folha mensal", 345, 907, 19, SOFT);
        label(money(f.getSaldo() - payroll), 755, 903, 25, f.getSaldo() < payroll ? red : WHITE, true);
        card(1194, 416, 684, 562, panel);
        label("MOVIMENTACOES", 1218, 435, 25, WHITE, true);
        const std::array<const char*, 3> filters = {"TODAS", "RECEITAS", "DESPESAS"};
        for (int i = 0; i < 3; ++i) {
            button(filters[i], 1218 + i * 211.f, 482, 199, 38, [this, i]{ financeFilter_ = i; financePage_ = 0; }, financeFilter_ == i);
        }
        button("+ RECEITA",1218,525,199,38,[this]{openFinance(true);},true);
        button("- DESPESA",1429,525,199,38,[this]{openFinance(false);});
        button("PAGAR FOLHA",1640,525,199,38,[this]{pay();});
        constexpr std::size_t rows = 5;
        const std::size_t last = filtered.empty() ? 0 : (filtered.size() - 1) / rows;
        financePage_ = std::min(financePage_, last);
        if (filtered.empty()) softText("Nenhuma transacao neste filtro.", 1218, 595, 19);
        for (std::size_t i = 0; i < rows && financePage_ * rows + i < filtered.size(); ++i) {
            auto t = f.getTransacao(static_cast<int>(filtered[financePage_ * rows + i]));
            const float y = 590.f + i * 62.f;
            box(1218, y, 636, 56, sf::Color(39, 45, 55, 195));
            const bool positive = t.getValor() >= 0;
            label(positive ? "+" : "-", 1230, y + 13, 24, positive ? green : red, true);
            label(shortText(t.getDescricao(), 28), 1262, y + 5, 17, WHITE, true);
            softText(t.getData(), 1262, y + 28, 15);
            label(money(t.getValor()), 1592, y + 16, 17, positive ? green : red, true);
        }
        button("ANTERIOR", 1218, 930, 180, 34, [this]{ if(financePage_ > 0) --financePage_; }, false, financePage_ > 0);
        label(std::to_string(financePage_ + 1) + " / " + std::to_string(last + 1), 1495, 936, 17, SOFT, true);
        button("PROXIMA", 1674, 930, 180, 34, [this]{ ++financePage_; }, false, financePage_ < last);
    }
    void standings() {
        pageHeading("CAMPEONATO / LIVE TABLE", "CLASSIFICACAO", "Emblemas de equipe, pontuacao e classificacao apos cada GP.");
        const auto rank=championship_.calcularClassificacao();
        card(321,287,765,674);card(1106,287,772,674);
        label("CONSTRUTORES",352,311,25,TEAL,true);
        label("PILOTOS",1135,311,25,TEAL,true);
        for(std::size_t i=0;i<11&&i<rank.equipes.size();++i){
            const auto& r=rank.equipes[i];const float y=365.f+static_cast<float>(i)*51.f;
            const bool hover=sf::FloatRect({335.f,y-4.f},{736.f,45.f}).contains(window_.mapPixelToCoords(sf::Mouse::getPosition(window_)));
            if(hover || r.equipe=="Mercedes")rounded(335,y-4,736,45,5,hover?sf::Color(54,64,77):sf::Color(20,68,65));
            label(std::to_string(i+1),350,y+7,16,SOFT,true);badge(r.equipe,397,y-1,38);
            label(shortText(r.equipe,22),455,y+6,18,WHITE,true);
            label(std::to_string(r.pontos)+" PTS",959,y+8,16,r.equipe=="Mercedes"?TEAL:SOFT,true);
            actions_.push_back({sf::FloatRect({335.f,y-4.f},{736.f,45.f}),[this,name=r.equipe]{selectedTeam_=name;}});
        }
        rankingPage_=std::min(rankingPage_,rank.pilotos.empty()?std::size_t(0):(rank.pilotos.size()-1)/11);
        for(std::size_t i=0;i<11&&rankingPage_*11+i<rank.pilotos.size();++i){
            const auto& r=rank.pilotos[rankingPage_*11+i];const float y=365.f+static_cast<float>(i)*51.f;
            if(r.equipe=="Mercedes")rounded(1121,y-4,741,45,8,sf::Color(0,68,63));
            label(std::to_string(rankingPage_*11+i+1),1135,y+7,16,SOFT,true);badge(r.equipe,1180,y-1,38);
            const auto code=driverCode(r.id);
            if (!code.empty()) if (const auto* photo=assets_.piloto(code)) imageFit(*photo,1221,y-2,48,47);
            label(shortText(r.piloto,26),1275,y+6,18,WHITE,true);
            label(std::to_string(r.pontos)+" PTS",1759,y+8,16,r.equipe=="Mercedes"?TEAL:SOFT,true);
        }
        button("ANTERIOR",1330,970,180,35,[this]{if(rankingPage_>0)--rankingPage_;},false,rankingPage_>0);
        button("PROXIMA",1660,970,180,35,[this]{++rankingPage_;},true,(rankingPage_+1)*11<rank.pilotos.size());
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
        const auto currentPilots=championship_.getMercedes().listarPilotos();
        for(std::size_t i=0;i<2 && i<currentPilots.size();++i){
            const float x=355.f+i*390.f;
            box(x,361,25,4,i?GOLD:TEAL);
            tinyLabel(shortText(currentPilots[i]->getNome(),30),x+36,355);
        }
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
    void openContract(const std::string& id) {
        const auto* pilot = championship_.getMercedes().buscarPiloto(id);
        if (!pilot) return;
        const auto& c = pilot->getContrato();
        contractId_ = id;
        contractInputs_ = {std::to_string(c.getDuracao()), fixed(c.getSalario(),2), fixed(c.getRescisao(),2)};
        contractError_.clear();
        contractFocus_ = 0;
        dialog_ = Dialog::Contrato;
    }
    void submitContract() {
        try {
            auto* pilot = championship_.getMercedes().buscarPiloto(contractId_);
            if (!pilot) throw std::invalid_argument("Piloto indisponivel.");
            std::size_t used = 0;
            const int duration = std::stoi(contractInputs_[0], &used);
            if (used != contractInputs_[0].size() || duration <= 0) throw std::invalid_argument("Duracao invalida.");
            auto amount = [this](int field) {
                auto value = contractInputs_[field];
                std::replace(value.begin(), value.end(), ',', '.');
                std::size_t end = 0;
                double result = std::stod(value, &end);
                if (end != value.size() || !std::isfinite(result) || result < 0 || result > 1e12)
                    throw std::invalid_argument("Valor invalido.");
                return result;
            };
            const Contrato renewed(duration, amount(1), amount(2));
            pilot->renovarContrato(renewed);
            status_ = "CONTRATO ATUALIZADO / " + pilot->getNome();
            dialog_ = Dialog::None;
        } catch (const std::exception&) {
            contractError_ = "Confira a duracao, salario e multa.";
        }
    }
    void adjustContract(int index, double step) {
        auto value = contractInputs_[index];
        std::replace(value.begin(),value.end(),',','.');
        double current = index == 0 ? 1. : 0.;
        try { current = std::stod(value); } catch (const std::exception&) {}
        const double minimum = index == 0 ? 1. : 0.;
        const double maximum = index == 0 ? 2147483647. : 1e12;
        if (!std::isfinite(current)) current = minimum;
        current = std::clamp(current+step,minimum,maximum);
        contractInputs_[index] = fixed(current,index==0?0:2);
        contractFocus_ = index;
    }
    void drawContractDialog(float x) {
        label("NOVA PROPOSTA",x+26,400,24,TEAL,true);
        const std::array<const char*,3> names = {"DURACAO (UNIDADE DO CADASTRO)",
            "SALARIO MENSAL EM R$", "MULTA RESCISORIA EM R$"};
        const std::array<double,3> steps = {1.,50000.,100000.};
        for (int i=0; i<3; ++i) {
            const float y = 452.f+i*98.f;
            tinyLabel(names[i],x+26,y);
            button("-",x+26,y+24,58,48,[this,i,steps]{adjustContract(i,-steps[i]);});
            rounded(x+94,y+24,568,48,12,
                    contractFocus_==i?sf::Color(28,73,69):sf::Color(32,48,56));
            label(contractInputs_[i]+(contractFocus_==i?"|":""),x+110,y+33,23,WHITE);
            actions_.push_back({sf::FloatRect({x+94,y+24},{568.f,48.f}),
                               [this,i]{contractFocus_=i;}});
            button("+",x+672,y+24,60,48,[this,i,steps]{adjustContract(i,steps[i]);});
        }
        const auto* pilot = championship_.getMercedes().buscarPiloto(contractId_);
        if (pilot) {
            auto value = contractInputs_[1];
            std::replace(value.begin(),value.end(),',','.');
            try {
                std::size_t used = 0;
                const double amount = std::stod(value,&used);
                if (used==value.size() && std::isfinite(amount) && amount>=0 && amount<=1e12) {
                    const double difference = amount-pilot->getContrato().getSalario();
                    tinyLabel("IMPACTO MENSAL NA FOLHA",x+26,752);
                    label((difference>0?"+":"")+money(difference),x+26,776,25,
                          difference>0?GOLD:TEAL,true);
                }
            } catch (const std::exception&) {}
        }
        label(contractError_,x+26,829,17,sf::Color(245,115,125));
        button("CANCELAR",x+26,875,260,52,[this]{dialog_=Dialog::None;});
        button("CONFIRMAR",x+300,875,432,52,[this]{submitContract();},true);
    }
    void openFinance(bool receita) {
        financeInputs_ = {};
        financeFocus_ = 0;
        financeError_.clear();
        dialog_ = receita ? Dialog::Receita : Dialog::Despesa;
    }
    void submitFinance() {
        try {
            const auto& description = financeInputs_[0];
            if (description.find_first_not_of(' ') == std::string::npos)
                throw std::invalid_argument("Informe uma descricao.");
            auto amount = financeInputs_[1];
            std::replace(amount.begin(),amount.end(),',','.');
            std::size_t used = 0;
            double value = std::stod(amount,&used);
            if (used != amount.size() || !std::isfinite(value) || value <= 0 || value > 1e12)
                throw std::invalid_argument("Informe um valor positivo valido.");
            auto& f = championship_.getMercedes().getFinanceiro();
            if (dialog_ == Dialog::Receita) f.adicionarFundos(value,currentDate(),description);
            else if (!f.removerFundos(value,currentDate(),description)) {
                financeError_ = "Saldo insuficiente.";
                return;
            }
            financePage_ = 0;
            financeFilter_ = 0;
            dialog_ = Dialog::None;
            status_ = "MOVIMENTACAO REGISTRADA";
        } catch (const std::exception&) {
            financeError_ = "Confira a descricao e o valor (ex.: 1500,50).";
        }
    }
    void drawFinanceDialog() {
        label(dialog_ == Dialog::Receita ? "REGISTRAR RECEITA" : "REGISTRAR DESPESA",670,360,31,WHITE,true);
        for (int i=0;i<2;++i) {
            const float y=425.f+i*77.f;
            tinyLabel(i==0?"DESCRICAO":"VALOR EM R$ (SEM SEPARADOR DE MILHAR)",670,y);
            box(670,y+20,570,42,financeFocus_==i?sf::Color(28,73,69):sf::Color(32,48,56));
            label(financeInputs_[i]+(financeFocus_==i?"|":""),682,y+26,19,WHITE);
            actions_.push_back({sf::FloatRect({670.f,y+20},{570.f,42.f}),[this,i]{financeFocus_=i;}});
        }
        label("DATA: "+currentDate(),670,580,16,SOFT);
        label(financeError_,670,601,15,sf::Color(245,115,125));
        button("CANCELAR",669,650,274,54,[this]{dialog_=Dialog::None;});
        button("CONFIRMAR",968,650,274,54,[this]{submitFinance();},true);
    }
    void drawDialog() {
        if(dialog_==Dialog::None || dialog_==Dialog::Contrato)return;
        actions_.clear();
        box(0,0,W,H,sf::Color(0,0,0,218));
        rounded(634,338,652,394,14,sf::Color(29,57,62));
        rounded(636,340,648,390,13,sf::Color(15,32,39));
        box(637,339,646,5,TEAL);
        if(dialog_==Dialog::Receita || dialog_==Dialog::Despesa){drawFinanceDialog();return;}
        const bool loading=dialog_==Dialog::Load;
        label(loading?"CARREGAR PROGRESSO":"ENCERRAR GERENCIAMENTO",670,377,35,WHITE,true);
        softText(loading?"O progresso salvo substituira os dados atuais.":"Deseja mesmo fechar o programa?",670,465,19);
        button("CANCELAR",669,627,274,65,[this]{dialog_=Dialog::None;});
        button(loading?"CARREGAR":"SAIR",968,627,274,65,[this,loading]{
            dialog_=Dialog::None;if(loading)load();else window_.close();},true);
    }
    // Renderiza a pagina com movimento ascendente suave na entrada.
    void render() {
        actions_.clear();window_.clear(BLACK);
        if(raceOpen_ && dialog_==Dialog::None) { raceControl();window_.display();return; }
        if(raceOpen_ && dialog_!=Dialog::None) { raceControl();drawDialog();window_.display();return; }
        const std::array<const char*,11> keys={"dashboard","calendar","race","cars","drivers","staff","finance","standings","statistics","market","reports"};
        const sf::Texture* background=backdropOk_?&backdrop_:nullptr;
        const auto padrao=backgrounds_.find("dashboard");
        if(padrao!=backgrounds_.end()) if(const auto* selected=assets_.fundo(padrao->second)) background=selected;
        const auto index=static_cast<std::size_t>(page_);
        if(index<keys.size()) {
            const auto it=backgrounds_.find(keys[index]);
            if(it!=backgrounds_.end()) if(const auto* selected=assets_.fundo(it->second)) background=selected;
        }
        if(background) {
            imageCover(*background,0,0,W,H);
            // A fotografia permanece visivel entre os paineis; o contraste aumenta nas extremidades.
            box(0,0,W,H,sf::Color(12,14,22,38));
            for (int i=0;i<48;++i) {
                const float t=static_cast<float>(i)/47.f;
                const auto alpha=static_cast<std::uint8_t>(75.f*t*t);
                box(0,H*i/48.f,W,H/48.f+1.f,sf::Color(8,10,16,alpha));
            }
        } else {
            // Alternativa neutra, sem texturas geometricas ou imagens esticadas.
            for (int i=0;i<90;++i) {
                const float t=static_cast<float>(i)/89.f;
                box(0,H*i/90.f,W,H/90.f+1.f,sf::Color(
                    static_cast<std::uint8_t>(47-27*t),
                    static_cast<std::uint8_t>(49-28*t),
                    static_cast<std::uint8_t>(59-29*t)));
            }
        }
        if(page_!=Page::Home){chrome();header();sidebar();}
        const sf::View normalView=window_.getView();
        if(phase_==Phase::In && page_!=Page::Home) {
            const float t=std::clamp(transition_/TRANSITION_IN,0.f,1.f);
            const float offset=20.f*std::pow(1.f-t,3.f);
            sf::View moving=normalView;
            moving.move({0.f,-offset});
            window_.setView(moving);
        }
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
        window_.setView(normalView);
        if(page_!=Page::Home)footer();
        drawTeamDetails();
        if (dialog_ == Dialog::None && introElapsed_ >= 1.8f) drawMusicNotice();
        drawDialog();
        if (introElapsed_ >= 1.8f) drawNotification();
        if (introElapsed_ < 1.8f) {
            const float opacity = std::clamp((1.8f-introElapsed_)/.55f,0.f,1.f);
            const auto alpha = static_cast<std::uint8_t>(255.f*opacity);
            box(0,0,W,H,sf::Color(8,13,19,alpha));
            if (const auto* logo=assets_.carregar("teams/mercedes_petronas.png")) {
                rounded(650,390,620,220,24,sf::Color(230,235,238,alpha));
                imageFit(*logo,680,410,560,180,sf::Color(255,255,255,alpha));
            } else {
                label("MERCEDES-AMG PETRONAS",625,480,42,sf::Color(242,249,248,alpha),true);
            }
            box(760,650,400*std::min(1.f,introElapsed_/1.25f),4,sf::Color(0,181,164,alpha));
            actions_.clear();
        }
        window_.display();
    }
};
} // namespace

int main() {
    try {GUI gui;gui.run();return 0;}
    catch(const std::exception& e){std::cerr<<"Falha ao iniciar a GUI: "<<e.what()<<'\n';return 1;}
}
