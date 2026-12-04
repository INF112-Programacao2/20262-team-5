
#include "gui/Aplicacaogui.hpp"
#include "Persistencia.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace gui {
namespace {

const sf::Color FUNDO(10, 14, 22);
const sf::Color PAINEL(22, 28, 40);
const sf::Color PAINEL_CLARO(29, 38, 52);
const sf::Color BORDA(48, 61, 76);
const sf::Color TURQUESA(0, 208, 190);
const sf::Color CINZA(174, 189, 199);
const sf::Color BRANCO(244, 248, 250);

std::string dinheiro(double valor) {
    std::ostringstream saida;
    saida << "R$ " << std::fixed
          << std::setprecision(2) << valor;
    return saida.str();
}

std::string numero(int valor) {
    return std::to_string(valor);
}

const char* nomeTela(Tela tela) {
    switch (tela) {
        case Tela::Inicio:
            return "HOME";
        case Tela::Calendario:
            return "CALENDARIO";
        case Tela::Garagem:
            return "GARAGEM";
        case Tela::Pilotos:
            return "PILOTOS";
        case Tela::Funcionarios:
            return "EQUIPE";
        case Tela::Financeiro:
            return "FINANCEIRO";
        case Tela::Classificacao:
            return "CLASSIFICACAO";
    }

    return "HOME";
}

} // namespace

AplicacaoGUI::AplicacaoGUI()
    : janela_(
          sf::VideoMode({LARGURA, ALTURA}),
          "Mercedes-AMG PETRONAS | F1 Manager",
          sf::Style::Titlebar | sf::Style::Close
      ),
      campeonato_(2026) {

    janela_.setFramerateLimit(60);

    campeonato_.carregarDadosPredefinidos();

    moral_ = std::make_unique<MoralEquipe>(campeonato_);

    carregarRecursos();
}

// ==========================================
// CARREGAMENTO DOS RECURSOS
// ==========================================

void AplicacaoGUI::carregarRecursos() {
    const std::string fontes[] = {
        "assets/fonts/gui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    bool carregouFonte = false;

    for (const auto& caminho : fontes) {
        if (fonte_.openFromFile(caminho)) {
            carregouFonte = true;
            break;
        }
    }

    if (!carregouFonte) {
        throw std::runtime_error(
            "Fonte nao encontrada. "
            "Adicione uma fonte TTF em assets/fonts/gui.ttf"
        );
    }

    fotoRussellCarregada_ = fotoRussell_.loadFromFile(
        "assets/images/pilotos/russell.jpg"
    );

    fotoAntonelliCarregada_ = fotoAntonelli_.loadFromFile(
        "assets/images/pilotos/antonelli.jpg"
    );

    const std::string nomesIcones[] = {
        "home",
        "calendario",
        "garagem",
        "pilotos",
        "equipe",
        "financeiro",
        "f1"
    };

    for (std::size_t i = 0; i < icones_.size(); ++i) {
        iconesCarregados_[i] = icones_[i].loadFromFile(
            "assets/icons/" + nomesIcones[i] + ".png"
        );
    }

    logoF1Carregado_ = logoF1_.loadFromFile(
        "assets/icons/f1.png"
    );
}

// ==========================================
// LOOP PRINCIPAL
// ==========================================

void AplicacaoGUI::executar() {
    while (janela_.isOpen()) {
        processarEventos();
        desenhar();
    }
}

// ==========================================
// EVENTOS - SFML 3
// ==========================================

void AplicacaoGUI::processarEventos() {
    while (const auto evento = janela_.pollEvent()) {
        if (evento->is<sf::Event::Closed>()) {
            janela_.close();
        }
        else if (
            const auto* clique =
                evento->getIf<sf::Event::MouseButtonPressed>()
        ) {
            if (clique->button != sf::Mouse::Button::Left) {
                continue;
            }

            const sf::Vector2f ponto =
                janela_.mapPixelToCoords(clique->position);

            for (const auto& botaoAtual : botoes_) {
                if (botaoAtual.area.contains(ponto)) {
                    botaoAtual.executar();
                    break;
                }
            }
        }
        else if (
            const auto* tecla =
                evento->getIf<sf::Event::KeyPressed>()
        ) {
            if (tecla->code == sf::Keyboard::Key::Escape) {
                telaAtual_ = Tela::Inicio;
            }
            else if (tecla->code == sf::Keyboard::Key::F5) {
                salvar();
            }
            else if (tecla->code == sf::Keyboard::Key::F9) {
                carregar();
            }
        }
    }
}

// ==========================================
// COMPONENTES VISUAIS
// ==========================================

void AplicacaoGUI::painel(
    float x,
    float y,
    float w,
    float h,
    sf::Color fundo,
    sf::Color borda
) {
    sf::RectangleShape forma({w, h});

    forma.setPosition({x, y});
    forma.setFillColor(fundo);
    forma.setOutlineColor(borda);

    forma.setOutlineThickness(
        borda == sf::Color::Transparent ? 0.f : 1.f
    );

    janela_.draw(forma);
}

void AplicacaoGUI::texto(
    const std::string& valor,
    float x,
    float y,
    unsigned tamanho,
    sf::Color cor,
    bool negrito
) {
    sf::Text elemento(fonte_, valor, tamanho);

    elemento.setFillColor(cor);
    elemento.setPosition({x, y});

    if (negrito) {
        elemento.setStyle(sf::Text::Bold);
    }

    janela_.draw(elemento);
}

void AplicacaoGUI::botao(
    const std::string& titulo,
    float x,
    float y,
    float w,
    float h,
    std::function<void()> acao,
    bool destaque
) {
    const auto mouse = janela_.mapPixelToCoords(
        sf::Mouse::getPosition(janela_)
    );

    const sf::FloatRect area({x, y}, {w, h});
    const bool sobre = area.contains(mouse);

    sf::Color fundo = destaque ? TURQUESA : PAINEL_CLARO;

    if (sobre) {
        fundo = destaque
            ? sf::Color(32, 231, 212)
            : sf::Color(53, 68, 84);
    }

    painel(
        x,
        y,
        w,
        h,
        fundo,
        destaque ? TURQUESA : BORDA
    );

    texto(
        titulo,
        x + 13,
        y + (h - 20) / 2.f - 2.f,
        16,
        destaque ? FUNDO : BRANCO,
        destaque
    );

    botoes_.push_back({
        area,
        std::move(acao)
    });
}

void AplicacaoGUI::foto(
    const sf::Texture& textura,
    bool carregada,
    float x,
    float y,
    float w,
    float h
) {
    painel(x, y, w, h, PAINEL_CLARO);

    if (!carregada) {
        texto(
            "FOTO",
            x + 20,
            y + h / 2.f - 12.f,
            18,
            CINZA
        );

        return;
    }

    sf::Sprite imagem(textura);

    const auto tamanho = textura.getSize();

    if (tamanho.x == 0 || tamanho.y == 0) {
        return;
    }

    const float escala = std::min(
        w / tamanho.x,
        h / tamanho.y
    );

    imagem.setScale({escala, escala});

    imagem.setPosition({
        x + (w - tamanho.x * escala) / 2.f,
        y + (h - tamanho.y * escala) / 2.f
    });

    janela_.draw(imagem);
}

// ==========================================
// BARRA SUPERIOR
// ==========================================

void AplicacaoGUI::desenharBarraSuperior() {
    painel(0, 0, LARGURA, 83, PAINEL);
    painel(0, 79, LARGURA, 4, TURQUESA);

    texto(
        "MERCEDES-AMG PETRONAS",
        28,
        13,
        23,
        BRANCO,
        true
    );

    texto(
        "F1 MANAGER  /  TEMPORADA " +
            numero(campeonato_.getTemporada()),
        30,
        48,
        14,
        CINZA
    );

    if (logoF1Carregado_) {
        sf::Sprite logo(logoF1_);

        const auto tamanho = logoF1_.getSize();

        const float escala = std::min(
            95.f / tamanho.x,
            44.f / tamanho.y
        );

        logo.setScale({escala, escala});
        logo.setPosition({831.f, 17.f});

        janela_.draw(logo);
    }

    texto(
        dinheiro(
            campeonato_.getMercedes()
                .getFinanceiro()
                .getSaldo()
        ),
        955,
        24,
        20,
        TURQUESA,
        true
    );
}

// ==========================================
// NAVEGACAO INFERIOR
// ==========================================

void AplicacaoGUI::desenharNavegacao() {
    constexpr float largura = 179.f;
    constexpr float inicioX = 13.f;

    const Tela telas[] = {
        Tela::Inicio,
        Tela::Calendario,
        Tela::Garagem,
        Tela::Pilotos,
        Tela::Funcionarios,
        Tela::Financeiro,
        Tela::Classificacao
    };

    painel(0, 643, LARGURA, 77, PAINEL);

    for (std::size_t i = 0; i < 7; ++i) {
        const Tela destino = telas[i];
        const bool selecionada = telaAtual_ == destino;

        const float x =
            inicioX + static_cast<float>(i) * largura;

        const sf::FloatRect area(
            {x, 654.f},
            {largura - 7.f, 49.f}
        );

        const auto mouse = janela_.mapPixelToCoords(
            sf::Mouse::getPosition(janela_)
        );

        sf::Color cor =
            selecionada ? TURQUESA : PAINEL_CLARO;

        if (area.contains(mouse) && !selecionada) {
            cor = sf::Color(53, 68, 84);
        }

        painel(
            x,
            654,
            largura - 7.f,
            49,
            cor,
            selecionada ? TURQUESA : BORDA
        );

        if (iconesCarregados_[i]) {
            sf::Sprite icone(icones_[i]);

            const auto tamanho = icones_[i].getSize();

            const float escala = std::min(
                24.f / tamanho.x,
                24.f / tamanho.y
            );

            icone.setScale({escala, escala});

            icone.setPosition({
                x + 10.f,
                666.f
            });

            janela_.draw(icone);
        }

        texto(
            nomeTela(destino),
            x + 42,
            668,
            13,
            selecionada ? FUNDO : BRANCO,
            selecionada
        );

        botoes_.push_back({
            area,
            [this, destino] {
                telaAtual_ = destino;
            }
        });
    }
}

// ==========================================
// RODAPE
// ==========================================

void AplicacaoGUI::desenharRodape() {
    painel(
        0,
        605,
        LARGURA,
        38,
        PAINEL_CLARO
    );

    texto(
        mensagem_,
        22,
        615,
        14,
        CINZA
    );

    texto(
        "F5 Salvar   F9 Carregar   ESC Home",
        935,
        615,
        13,
        TURQUESA
    );
}

// ==========================================
// DESENHO PRINCIPAL
// ==========================================

void AplicacaoGUI::desenhar() {
    botoes_.clear();

    janela_.clear(FUNDO);

    desenharBarraSuperior();

    switch (telaAtual_) {
        case Tela::Inicio:
            desenharInicio();
            break;

        case Tela::Calendario:
            desenharCalendario();
            break;

        case Tela::Garagem:
            desenharGaragem();
            break;

        case Tela::Pilotos:
            desenharPilotos();
            break;

        case Tela::Funcionarios:
            desenharFuncionarios();
            break;

        case Tela::Financeiro:
            desenharFinanceiro();
            break;

        case Tela::Classificacao:
            desenharClassificacao();
            break;
    }

    desenharRodape();
    desenharNavegacao();

    janela_.display();
}

// ==========================================
// DASHBOARD INICIAL
// ==========================================

void AplicacaoGUI::desenharInicio() {
    const auto& equipe = campeonato_.getMercedes();
    const auto pilotos = equipe.listarPilotos();

    const Corrida* proxima =
        campeonato_.getCorridaAtual();

    const auto classificacao =
        campeonato_.calcularClassificacao();

    painel(20, 102, 340, 224, PAINEL, BORDA);

    texto(
        "VISAO GERAL",
        38,
        119,
        16,
        TURQUESA,
        true
    );

    texto(
        "Mercedes-AMG PETRONAS",
        38,
        154,
        21,
        BRANCO,
        true
    );

    texto("Saldo", 38, 204, 14, CINZA);

    texto(
        dinheiro(equipe.getFinanceiro().getSaldo()),
        38,
        226,
        20,
        BRANCO
    );

    texto(
        "Posicao no campeonato",
        38,
        271,
        14,
        CINZA
    );

    int posicao = 1;

    for (const auto& item : classificacao.equipes) {
        if (item.equipe == equipe.getNome()) {
            break;
        }

        ++posicao;
    }

    texto(
        std::to_string(posicao) + "o lugar",
        231,
        268,
        18,
        TURQUESA,
        true
    );

    for (
        std::size_t i = 0;
        i < 2 && i < pilotos.size();
        ++i
    ) {
        const float x = 378.f + i * 216.f;

        painel(x, 102, 200, 224, PAINEL, BORDA);

        foto(
            i == 0 ? fotoRussell_ : fotoAntonelli_,
            i == 0
                ? fotoRussellCarregada_
                : fotoAntonelliCarregada_,
            x + 12,
            114,
            176,
            136
        );

        texto(
            pilotos[i]->getNome(),
            x + 12,
            261,
            14,
            BRANCO,
            true
        );

        texto(
            "Pontos: " + numero(pilotos[i]->getPontos()),
            x + 12,
            286,
            14,
            TURQUESA
        );
    }

    painel(830, 102, 430, 224, PAINEL, BORDA);

    texto(
        "PROXIMO GRANDE PREMIO",
        848,
        120,
        17,
        TURQUESA,
        true
    );

    if (proxima != nullptr) {
        auto pista = proxima->getCircuito();

        texto(
            pista.getNome(),
            848,
            161,
            22,
            BRANCO,
            true
        );

        texto(
            pista.getPais() + "  |  " + proxima->getData(),
            848,
            204,
            16,
            CINZA
        );

        texto(
            "Etapa " +
                numero(
                    static_cast<int>(
                        campeonato_.getEtapaAtual() + 1
                    )
                ) +
                "/" +
                numero(
                    static_cast<int>(
                        campeonato_.quantidadeEtapas()
                    )
                ),
            848,
            243,
            17,
            BRANCO
        );
    }
    else {
        texto(
            "Temporada finalizada",
            848,
            171,
            20,
            BRANCO
        );
    }

    painel(20, 343, 810, 242, PAINEL, BORDA);

    texto(
        "CENTRAL DE DECISOES",
        38,
        361,
        17,
        TURQUESA,
        true
    );

    texto(
        "As acoes alteram os dados reais da temporada.",
        38,
        398,
        16,
        CINZA
    );

    botao(
        "SIMULAR GP",
        38,
        453,
        221,
        54,
        [this] {
            simularGP();
        },
        true
    );

    botao(
        "AVANCAR ETAPA",
        275,
        453,
        231,
        54,
        [this] {
            avancarEtapa();
        }
    );

    botao(
        "SALVAR",
        522,
        453,
        130,
        54,
        [this] {
            salvar();
        }
    );

    botao(
        "CARREGAR",
        666,
        453,
        143,
        54,
        [this] {
            carregar();
        }
    );

    painel(848, 343, 412, 242, PAINEL, BORDA);

    texto(
        "CLASSIFICACAO DE CONSTRUTORES",
        864,
        361,
        16,
        TURQUESA,
        true
    );

    for (
        std::size_t i = 0;
        i < 5 && i < classificacao.equipes.size();
        ++i
    ) {
        const auto& item = classificacao.equipes[i];

        texto(
            numero(static_cast<int>(i + 1)) +
                "   " + item.equipe,
            866,
            402 + static_cast<float>(i) * 34,
            15,
            BRANCO
        );

        texto(
            numero(item.pontos) + " pts",
            1130,
            402 + static_cast<float>(i) * 34,
            15,
            CINZA
        );
    }
}

// ==========================================
// CALENDARIO
// ==========================================

void AplicacaoGUI::desenharCalendario() {
    texto(
        "CALENDARIO DA TEMPORADA",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const std::size_t inicio = std::min(
        campeonato_.getEtapaAtual(),
        campeonato_.quantidadeEtapas()
    );

    for (
        std::size_t i = 0;
        i < 9 &&
        inicio + i < campeonato_.quantidadeEtapas();
        ++i
    ) {
        const std::size_t indice = inicio + i;

        const Corrida& corrida =
            campeonato_.getCorrida(indice);

        auto pista = corrida.getCircuito();

        const float y =
            159.f + static_cast<float>(i) * 46.f;

        painel(24, y, 1230, 40, PAINEL, BORDA);

        texto(
            numero(static_cast<int>(indice + 1)),
            43,
            y + 8,
            15,
            TURQUESA,
            true
        );

        texto(
            pista.getNome(),
            99,
            y + 8,
            16,
            BRANCO
        );

        texto(
            pista.getPais(),
            597,
            y + 8,
            15,
            CINZA
        );

        texto(
            corrida.getData(),
            867,
            y + 8,
            15,
            CINZA
        );

        texto(
            corrida.getEstado() == EstadoCorrida::FINALIZADA
                ? "FINALIZADO"
                : "PENDENTE",
            1100,
            y + 8,
            13,
            TURQUESA
        );
    }
}

// ==========================================
// GARAGEM
// ==========================================

void AplicacaoGUI::desenharGaragem() {
    texto(
        "GARAGEM E DESENVOLVIMENTO",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const auto pilotos =
        campeonato_.getMercedes().listarPilotos();

    if (pilotos.empty()) {
        return;
    }

    pilotoSelecionado_ = std::min(
        pilotoSelecionado_,
        pilotos.size() - 1
    );

    for (
        std::size_t i = 0;
        i < pilotos.size() && i < 2;
        ++i
    ) {
        const float x =
            30.f + static_cast<float>(i) * 300.f;

        const std::string nome =
            pilotos[i]->getNome();

        botao(
            nome,
            x,
            168,
            277,
            48,
            [this, i] {
                pilotoSelecionado_ = i;
            },
            pilotoSelecionado_ == i
        );
    }

    const Piloto* piloto =
        pilotos[pilotoSelecionado_];

    const Carro& carro = piloto->getCarro();

    painel(30, 244, 1200, 312, PAINEL, BORDA);

    texto(
        "PILOTO: " + piloto->getNome(),
        54,
        265,
        23,
        BRANCO,
        true
    );

    texto(
        "MODELO: " + carro.getModelo(),
        54,
        318,
        18,
        CINZA
    );

    texto(
        "DESEMPENHO: " +
            std::to_string(
                static_cast<int>(
                    carro.calcularDesempenho()
                )
            ),
        54,
        361,
        20,
        TURQUESA,
        true
    );

    texto(
        "CONDICAO: " +
            std::to_string(
                static_cast<int>(carro.getCondicao())
            ) +
            "%",
        54,
        403,
        20,
        BRANCO
    );

    botao(
        "MELHORAR MOTOR (+2) / R$ 500000",
        596,
        320,
        540,
        55,
        [this] {
            melhorarMotor();
        },
        true
    );

    botao(
        "MANUTENCAO (+10) / R$ 100000",
        596,
        398,
        540,
        55,
        [this] {
            realizarManutencao();
        }
    );
}

// ==========================================
// PILOTOS
// ==========================================

void AplicacaoGUI::desenharPilotos() {
    texto(
        "PILOTOS MERCEDES",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const auto pilotos =
        campeonato_.getMercedes().listarPilotos();

    for (
        std::size_t i = 0;
        i < pilotos.size() && i < 2;
        ++i
    ) {
        const float x =
            80.f + static_cast<float>(i) * 590.f;

        painel(x, 166, 535, 392, PAINEL, BORDA);

        foto(
            i == 0 ? fotoRussell_ : fotoAntonelli_,
            i == 0
                ? fotoRussellCarregada_
                : fotoAntonelliCarregada_,
            x + 18,
            183,
            235,
            280
        );

        texto(
            pilotos[i]->getNome(),
            x + 267,
            210,
            19,
            BRANCO,
            true
        );

        texto(
            "ID: " + pilotos[i]->getId(),
            x + 267,
            254,
            16,
            CINZA
        );

        texto(
            "Pontos: " +
                numero(pilotos[i]->getPontos()),
            x + 267,
            308,
            17,
            TURQUESA
        );

        texto(
            "Vitorias: " +
                numero(pilotos[i]->getVitorias()),
            x + 267,
            351,
            17,
            BRANCO
        );

        texto(
            "Habilidade: " +
                numero(
                    static_cast<int>(
                        pilotos[i]->getHabilidade()
                    )
                ),
            x + 267,
            392,
            16,
            CINZA
        );
    }
}

// ==========================================
// FUNCIONARIOS E MORAL
// ==========================================

void AplicacaoGUI::desenharFuncionarios() {
    texto(
        "PESSOAL E MORAL",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const auto& equipe =
        campeonato_.getMercedes();

    painel(29, 166, 1200, 382, PAINEL, BORDA);

    texto(
        "Funcionarios cadastrados",
        54,
        198,
        18,
        CINZA
    );

    texto(
        numero(
            static_cast<int>(
                equipe.quantidadeFuncionarios()
            )
        ),
        54,
        233,
        31,
        TURQUESA,
        true
    );

    texto(
        "Folha salarial mensal",
        54,
        301,
        18,
        CINZA
    );

    texto(
        dinheiro(equipe.folhaSalarialMensal()),
        54,
        339,
        25,
        BRANCO,
        true
    );

    botao(
        "PAGAR FOLHA MENSAL",
        54,
        437,
        390,
        58,
        [this] {
            pagarSalarios();
        },
        true
    );

    texto(
        "MORAL DA EQUIPE",
        553,
        201,
        18,
        TURQUESA,
        true
    );

    if (moral_) {
        const std::string relatorio =
            moral_->relatorio(campeonato_);

        std::istringstream linhas(relatorio);
        std::string linha;

        int exibidas = 0;

        while (
            std::getline(linhas, linha) &&
            exibidas < 8
        ) {
            if (linha.size() > 63) {
                linha.resize(63);
            }

            texto(
                linha,
                553,
                246 + exibidas * 30.f,
                14,
                CINZA
            );

            ++exibidas;
        }
    }
}

// ==========================================
// FINANCEIRO
// ==========================================

void AplicacaoGUI::desenharFinanceiro() {
    texto(
        "CENTRAL FINANCEIRA",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const Financeiro& financeiro =
        campeonato_.getMercedes().getFinanceiro();

    const std::string titulos[] = {
        "SALDO ATUAL",
        "ORCAMENTO INICIAL",
        "RECEITAS",
        "DESPESAS"
    };

    const double valores[] = {
        financeiro.getSaldo(),
        financeiro.getOrcamento(),
        financeiro.getReceitasTotais(),
        financeiro.getDespesasTotais()
    };

    for (int i = 0; i < 4; ++i) {
        const float x =
            30.f + static_cast<float>(i % 2) * 620.f;

        const float y =
            167.f + static_cast<float>(i / 2) * 190.f;

        painel(x, y, 594, 165, PAINEL, BORDA);

        texto(
            titulos[i],
            x + 21,
            y + 23,
            17,
            TURQUESA,
            true
        );

        texto(
            dinheiro(valores[i]),
            x + 21,
            y + 72,
            27,
            BRANCO,
            true
        );
    }
}

// ==========================================
// CLASSIFICACAO
// ==========================================

void AplicacaoGUI::desenharClassificacao() {
    texto(
        "CLASSIFICACAO DO CAMPEONATO",
        25,
        108,
        24,
        BRANCO,
        true
    );

    const auto dados =
        campeonato_.calcularClassificacao();

    painel(25, 159, 598, 422, PAINEL, BORDA);
    painel(639, 159, 615, 422, PAINEL, BORDA);

    texto(
        "CONSTRUTORES",
        47,
        177,
        18,
        TURQUESA,
        true
    );

    texto(
        "PILOTOS",
        660,
        177,
        18,
        TURQUESA,
        true
    );

    for (
        std::size_t i = 0;
        i < 10 && i < dados.equipes.size();
        ++i
    ) {
        const auto& item = dados.equipes[i];

        const float y =
            221.f + static_cast<float>(i) * 33.f;

        texto(
            numero(static_cast<int>(i + 1)) +
                "   " + item.equipe,
            48,
            y,
            15,
            BRANCO
        );

        texto(
            numero(item.pontos) + " pts",
            493,
            y,
            15,
            CINZA
        );
    }

    for (
        std::size_t i = 0;
        i < 10 && i < dados.pilotos.size();
        ++i
    ) {
        const auto& item = dados.pilotos[i];

        const float y =
            221.f + static_cast<float>(i) * 33.f;

        texto(
            numero(static_cast<int>(i + 1)) +
                "   " + item.piloto,
            661,
            y,
            15,
            BRANCO
        );

        texto(
            numero(item.pontos) + " pts",
            1133,
            y,
            15,
            CINZA
        );
    }
}

// ==========================================
// SIMULACAO DE GP
// ==========================================

void AplicacaoGUI::simularGP() {
    const Corrida* corrida =
        campeonato_.getCorridaAtual();

    if (!corrida) {
        mensagem_ = "Temporada encerrada.";
        return;
    }

    if (
        corrida->getEstado() !=
        EstadoCorrida::NAO_INICIADA
    ) {
        mensagem_ =
            "GP ja simulado. Avance para a proxima etapa.";
        return;
    }

    try {
        moral_->sincronizar(campeonato_);

        campeonato_.simularEtapa(
            simulador_,
            moral_.get()
        );

        moral_->registrarResultado(
            campeonato_,
            campeonato_.getCorrida(
                campeonato_.getEtapaAtual()
            )
        );

        evolucao_.registrar(campeonato_);

        mensagem_ =
            "GP simulado! Consulte a classificacao.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Erro na corrida: ") +
            erro.what();
    }
}

// ==========================================
// AVANCAR ETAPA
// ==========================================

void AplicacaoGUI::avancarEtapa() {
    try {
        campeonato_.avancarEtapa();

        mensagem_ = campeonato_.temporadaFinalizada()
            ? "Temporada finalizada."
            : "Proxima etapa liberada.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Nao foi possivel avancar: ") +
            erro.what();
    }
}

// ==========================================
// MELHORAR MOTOR
// ==========================================

void AplicacaoGUI::melhorarMotor() {
    try {
        const auto pilotos =
            campeonato_.getMercedes().listarPilotos();

        if (pilotoSelecionado_ >= pilotos.size()) {
            return;
        }

        const Corrida* gp =
            campeonato_.getCorridaAtual();

        const std::string data = gp
            ? gp->getData()
            : campeonato_.getCorrida(
                  campeonato_.quantidadeEtapas() - 1
              ).getData();

        const bool ok =
            campeonato_.getMercedes().melhorarCarro(
                pilotos[pilotoSelecionado_]->getId(),
                "motor",
                2.0,
                500000.0,
                data
            );

        if (ok) {
            moral_->registrarMelhoria(
                pilotos[pilotoSelecionado_]->getId()
            );
        }

        mensagem_ = ok
            ? "Melhoria do motor concluida."
            : "Melhoria recusada pelo gerenciamento.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Erro na melhoria: ") +
            erro.what();
    }
}

// ==========================================
// MANUTENCAO
// ==========================================

void AplicacaoGUI::realizarManutencao() {
    try {
        const auto pilotos =
            campeonato_.getMercedes().listarPilotos();

        if (pilotoSelecionado_ >= pilotos.size()) {
            return;
        }

        const Corrida* gp =
            campeonato_.getCorridaAtual();

        const std::string data = gp
            ? gp->getData()
            : campeonato_.getCorrida(
                  campeonato_.quantidadeEtapas() - 1
              ).getData();

        const bool ok =
            campeonato_.getMercedes().realizarManutencao(
                pilotos[pilotoSelecionado_]->getId(),
                10.0,
                100000.0,
                data
            );

        if (ok) {
            moral_->registrarMelhoria(
                pilotos[pilotoSelecionado_]->getId()
            );
        }

        mensagem_ = ok
            ? "Manutencao realizada."
            : "Manutencao nao realizada.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Erro na manutencao: ") +
            erro.what();
    }
}

// ==========================================
// PAGAMENTO DE SALARIOS
// ==========================================

void AplicacaoGUI::pagarSalarios() {
    try {
        const Corrida* gp =
            campeonato_.getCorridaAtual();

        const std::string data = gp
            ? gp->getData()
            : campeonato_.getCorrida(
                  campeonato_.quantidadeEtapas() - 1
              ).getData();

        const bool ok =
            campeonato_.getMercedes().pagarFolhaMensal(
                data.substr(0, 7)
            );

        if (ok) {
            moral_->registrarPagamentoSalarios();
        }

        mensagem_ = ok
            ? "Folha salarial paga."
            : "Folha ja paga ou saldo insuficiente.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Erro no pagamento: ") +
            erro.what();
    }
}

// ==========================================
// SALVAR
// ==========================================

void AplicacaoGUI::salvar() {
    try {
        Persistencia::salvar(
            campeonato_,
            simulador_
        );

        evolucao_.salvar(campeonato_);
        moral_->salvar(campeonato_);

        mensagem_ =
            "Temporada, evolucao e moral salvas.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Falha ao salvar: ") +
            erro.what();
    }
}

// ==========================================
// CARREGAR
// ==========================================

void AplicacaoGUI::carregar() {
    try {
        Persistencia::carregar(
            campeonato_,
            simulador_
        );

        evolucao_ = EvolucaoMercedes{};

        evolucao_.carregar(campeonato_);

        moral_ =
            std::make_unique<MoralEquipe>(campeonato_);

        moral_->carregar(campeonato_);

        mensagem_ =
            "Temporada carregada com sucesso.";
    }
    catch (const std::exception& erro) {
        mensagem_ =
            std::string("Falha ao carregar: ") +
            erro.what();
    }
}

} // namespace gui
