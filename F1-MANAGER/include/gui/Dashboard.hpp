
#ifndef DASHBOARD_HPP
#define DASHBOARD_HPP

#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <iomanip>

#include "TemaVisual.hpp"
#include "ComponentesVisuais.hpp"
#include "GerenciadorTexturas.hpp"
#include "Navegacao.hpp"

struct PilotoDashboard {
    std::string nome;
    std::string sobrenome;
    std::string codigo;
    std::string equipe;
    std::string nacionalidade;

    int numero = 0;
    int pontos = 0;
};

struct EquipeDashboard {
    std::string nome;
    std::string codigo;

    int pontos = 0;
};

struct GrandePremioDashboard {
    std::string nome;
    std::string circuito;
    std::string pais;
    std::string data;
    std::string imagemCircuito;

    int etapa = 0;
    int voltas = 0;
};

struct DadosDashboard {
    std::string temporada;
    std::string data;
    std::string objetivo;

    double saldo = 0.0;
    double receitas = 0.0;
    double despesas = 0.0;

    std::vector<PilotoDashboard> pilotos;
    std::vector<EquipeDashboard> classificacao;

    GrandePremioDashboard proximoGP;
};

class Dashboard {
private:
    ComponentesVisuais& visual;
    GerenciadorTexturas& texturas;
    Navegacao& navegacao;

    std::string formatarDinheiro(double valor) const {
        std::ostringstream saida;

        saida << "$" << std::fixed << std::setprecision(2);

        if (std::abs(valor) >= 1000000.0) {
            saida << valor / 1000000.0 << "M";
        } else if (std::abs(valor) >= 1000.0) {
            saida << valor / 1000.0 << "K";
        } else {
            saida << valor;
        }

        return saida.str();
    }

    void desenharEquipe(
        const DadosDashboard& dados,
        bool clicou
    ) {
        const float x = 20.f;
        const float y = 80.f;
        const float largura = 340.f;
        const float altura = 305.f;

        visual.painel(x, y, largura, altura);

        visual.imagem(
            texturas.equipe("mercedes"),
            x + 20.f, y + 15.f,
            125.f, 70.f
        );

        visual.texto(
            "MERCEDES-AMG",
            x + 20.f, y + 100.f,
            31, TemaVisual::TEXTO, true
        );

        visual.texto(
            "PETRONAS FORMULA ONE TEAM",
            x + 20.f, y + 138.f,
            19, TemaVisual::PETRONAS, true
        );

        visual.retangulo(
            x + 20.f, y + 180.f,
            largura - 40.f, 1.f,
            TemaVisual::BORDA
        );

        visual.texto(
            "OBJETIVO DA TEMPORADA",
            x + 20.f, y + 190.f,
            15, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            dados.objetivo,
            x + 20.f, y + 215.f,
            23, TemaVisual::TEXTO, true
        );

        if (visual.botao(
            "GERENCIAR EQUIPE",
            x + 20.f, y + 260.f,
            largura - 40.f, 32.f,
            clicou
        )) {
            navegacao.navegar(Tela::Funcionarios);
        }
    }

    void desenharPiloto(
        const PilotoDashboard& piloto,
        float x, float y,
        bool clicou
    ) {
        const float largura = 205.f;
        const float altura = 305.f;

        visual.painel(x, y, largura, altura);

        // Emblema da equipe atras do retrato.
        visual.imagem(
            texturas.silhueta(piloto.equipe),
            x + 35.f, y + 8.f,
            135.f, 115.f,
            sf::Color(255, 255, 255, 65)
        );

        // Fotografia real do piloto.
        visual.imagem(
            texturas.piloto(piloto.codigo),
            x + 5.f, y + 38.f,
            largura - 10.f, 195.f
        );

        visual.retangulo(
            x, y + 225.f,
            largura, 80.f,
            TemaVisual::FUNDO
        );

        visual.retangulo(
            x, y + 225.f,
            largura, 3.f,
            TemaVisual::PETRONAS
        );

        visual.texto(
            piloto.nome,
            x + 12.f, y + 234.f,
            16, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            piloto.sobrenome,
            x + 12.f, y + 251.f,
            25, TemaVisual::TEXTO, true
        );

        visual.imagem(
            texturas.bandeira(piloto.nacionalidade),
            x + 164.f, y + 240.f,
            27.f, 27.f
        );

        visual.texto(
            "#" + std::to_string(piloto.numero),
            x + 12.f, y + 280.f,
            15, TemaVisual::PETRONAS, true
        );

        visual.texto(
            std::to_string(piloto.pontos) + " PTS",
            x + 115.f, y + 280.f,
            15, TemaVisual::PRATA
        );

        if (clicou && visual.mouseSobre(
            x, y, largura, altura
        )) {
            navegacao.navegar(Tela::Pilotos);
        }
    }

    void desenharFinanceiro(
        const DadosDashboard& dados,
        bool clicou
    ) {
        const float x = 810.f;
        const float y = 80.f;
        const float largura = 450.f;
        const float altura = 305.f;

        visual.painel(
            x, y, largura, altura,
            "RESUMO FINANCEIRO"
        );

        visual.texto(
            "ORCAMENTO DISPONIVEL",
            x + 20.f, y + 60.f,
            17, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            formatarDinheiro(dados.saldo),
            x + 20.f, y + 80.f,
            42, TemaVisual::TEXTO, true
        );

        const double maiorValor = std::max({
            std::abs(dados.receitas),
            std::abs(dados.despesas),
            1.0
        });

        visual.texto(
            "Receitas",
            x + 20.f, y + 145.f,
            17, TemaVisual::TEXTO
        );

        visual.texto(
            formatarDinheiro(dados.receitas),
            x + 300.f, y + 145.f,
            19, TemaVisual::POSITIVO, true
        );

        visual.barraProgresso(
            x + 20.f, y + 173.f,
            largura - 40.f, 8.f,
            static_cast<float>(
                std::abs(dados.receitas) / maiorValor
            ),
            TemaVisual::POSITIVO
        );

        visual.texto(
            "Despesas",
            x + 20.f, y + 193.f,
            17, TemaVisual::TEXTO
        );

        visual.texto(
            formatarDinheiro(dados.despesas),
            x + 300.f, y + 193.f,
            19, TemaVisual::NEGATIVO, true
        );

        visual.barraProgresso(
            x + 20.f, y + 221.f,
            largura - 40.f, 8.f,
            static_cast<float>(
                std::abs(dados.despesas) / maiorValor
            ),
            TemaVisual::NEGATIVO
        );

        if (visual.botao(
            "ABRIR FINANCAS",
            x + 20.f, y + 260.f,
            largura - 40.f, 32.f,
            clicou
        )) {
            navegacao.navegar(Tela::Financeiro);
        }
    }

    void desenharClassificacao(
        const DadosDashboard& dados,
        bool clicou
    ) {
        const float x = 20.f;
        const float y = 400.f;
        const float largura = 600.f;
        const float altura = 310.f;

        visual.painel(
            x, y, largura, altura,
            "CLASSIFICACAO DOS CONSTRUTORES"
        );

        visual.texto(
            "POS",
            x + 20.f, y + 52.f,
            14, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            "EQUIPE",
            x + 100.f, y + 52.f,
            14, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            "PTS",
            x + 535.f, y + 52.f,
            14, TemaVisual::TEXTO_SECUNDARIO
        );

        auto equipes = dados.classificacao;

        std::stable_sort(
            equipes.begin(),
            equipes.end(),
            [](const EquipeDashboard& a,
               const EquipeDashboard& b) {
                return a.pontos > b.pontos;
            }
        );

        const std::size_t limite =
            std::min<std::size_t>(equipes.size(), 7);

        for (std::size_t i = 0; i < limite; ++i) {
            const auto& equipe = equipes[i];

            float linhaY = y + 72.f + i * 28.f;

            bool mercedes =
                equipe.codigo == "mercedes";

            if (mercedes) {
                visual.retangulo(
                    x + 10.f, linhaY,
                    largura - 20.f, 27.f,
                    sf::Color(0, 181, 164, 45)
                );
            }

            visual.texto(
                std::to_string(i + 1),
                x + 25.f, linhaY + 3.f,
                17, TemaVisual::TEXTO, true
            );

            visual.imagem(
                texturas.equipe(equipe.codigo),
                x + 60.f, linhaY + 2.f,
                26.f, 24.f
            );

            visual.texto(
                equipe.nome,
                x + 100.f, linhaY + 3.f,
                17, TemaVisual::TEXTO
            );

            visual.texto(
                std::to_string(equipe.pontos),
                x + 535.f, linhaY + 3.f,
                17, TemaVisual::TEXTO, true
            );
        }

        if (visual.botao(
            "CLASSIFICACAO COMPLETA",
            x + 15.f, y + 275.f,
            largura - 30.f, 25.f,
            clicou
        )) {
            navegacao.navegar(Tela::Classificacao);
        }
    }

    void desenharProximoGP(
        const GrandePremioDashboard& gp,
        bool clicou
    ) {
        const float x = 635.f;
        const float y = 400.f;
        const float largura = 625.f;
        const float altura = 310.f;

        visual.painel(
            x, y, largura, altura,
            "PROXIMO GRANDE PREMIO"
        );

        visual.imagem(
            texturas.bandeira(gp.pais),
            x + 20.f, y + 65.f,
            43.f, 43.f
        );

        visual.texto(
            gp.nome,
            x + 75.f, y + 60.f,
            32, TemaVisual::TEXTO, true
        );

        visual.texto(
            gp.circuito,
            x + 75.f, y + 100.f,
            20, TemaVisual::TEXTO_SECUNDARIO
        );

        visual.texto(
            "ETAPA " + std::to_string(gp.etapa),
            x + 20.f, y + 150.f,
            18, TemaVisual::PETRONAS, true
        );

        visual.texto(
            gp.data,
            x + 20.f, y + 185.f,
            19, TemaVisual::TEXTO
        );

        visual.texto(
            std::to_string(gp.voltas) + " VOLTAS",
            x + 20.f, y + 215.f,
            19, TemaVisual::TEXTO
        );

        if (!gp.imagemCircuito.empty()) {
            visual.imagem(
                texturas.circuito(gp.imagemCircuito),
                x + 300.f, y + 60.f,
                290.f, 185.f
            );
        }

        if (visual.botao(
            "PREPARACAO PARA A CORRIDA",
            x + 20.f, y + 265.f,
            largura - 40.f, 32.f,
            clicou, true
        )) {
            navegacao.navegar(Tela::Corridas);
        }
    }

public:
    Dashboard(
        ComponentesVisuais& visual,
        GerenciadorTexturas& texturas,
        Navegacao& navegacao
    ) : visual(visual),
        texturas(texturas),
        navegacao(navegacao) {}

    void desenhar(
        const DadosDashboard& dados,
        bool clicou
    ) {
        desenharEquipe(dados, clicou);

        if (!dados.pilotos.empty()) {
            desenharPiloto(
                dados.pilotos[0],
                375.f, 80.f,
                clicou
            );
        }

        if (dados.pilotos.size() > 1) {
            desenharPiloto(
                dados.pilotos[1],
                590.f, 80.f,
                clicou
            );
        }

        desenharFinanceiro(dados, clicou);
        desenharClassificacao(dados, clicou);
        desenharProximoGP(dados.proximoGP, clicou);
    }
};

#endif
