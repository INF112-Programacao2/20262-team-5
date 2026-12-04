
#ifndef NAVEGACAO_HPP
#define NAVEGACAO_HPP

#include <array>
#include <string>
#include <SFML/Graphics.hpp>

#include "TemaVisual.hpp"
#include "ComponentesVisuais.hpp"
#include "GerenciadorTexturas.hpp"

enum class Tela {
    Dashboard,
    Mensagens,
    Calendario,
    Corridas,
    Carros,
    Pilotos,
    Funcionarios,
    Mercado,
    Instalacoes,
    Financeiro,
    Estatisticas,
    Classificacao
};

struct Aba {
    Tela tela;
    std::string titulo;
    std::string icone;
};

class Navegacao {
private:
    Tela telaAtual = Tela::Dashboard;
    Tela telaAnterior = Tela::Dashboard;

    sf::Clock relogioTransicao;

    const std::array<Aba, 12> abas = {{
        {Tela::Dashboard, "Inicio", "dashboard"},
        {Tela::Mensagens, "Mensagens", "inbox"},
        {Tela::Calendario, "Calendario", "calendar"},
        {Tela::Corridas, "Corridas", "race"},
        {Tela::Carros, "Carros", "cars"},
        {Tela::Pilotos, "Pilotos", "drivers"},
        {Tela::Funcionarios, "Equipe", "staff"},
        {Tela::Mercado, "Mercado", "scouting"},
        {Tela::Instalacoes, "Fabrica", "facilities"},
        {Tela::Financeiro, "Financas", "finance"},
        {Tela::Estatisticas, "Dados", "statistics"},
        {Tela::Classificacao, "Ranking", "standings"}
    }};

public:
    Tela getTelaAtual() const {
        return telaAtual;
    }

    Tela getTelaAnterior() const {
        return telaAnterior;
    }

    void navegar(Tela destino) {
        if (destino == telaAtual)
            return;

        telaAnterior = telaAtual;
        telaAtual = destino;

        relogioTransicao.restart();
    }

    void voltar() {
        navegar(telaAnterior);
    }

    std::string getTitulo() const {
        for (const auto& aba : abas) {
            if (aba.tela == telaAtual)
                return aba.titulo;
        }

        return "";
    }

    std::string getIcone() const {
        for (const auto& aba : abas) {
            if (aba.tela == telaAtual)
                return aba.icone;
        }

        return "dashboard";
    }

    float progressoTransicao() const {
        float tempo =
            relogioTransicao.getElapsedTime().asSeconds();

        return std::clamp(
            tempo / TemaVisual::TRANSICAO_TELA,
            0.f,
            1.f
        );
    }

    void desenhar(
        ComponentesVisuais& componentes,
        GerenciadorTexturas& texturas,
        bool clicou
    ) {
        const float largura =
            static_cast<float>(TemaVisual::LARGURA);

        const float altura =
            static_cast<float>(TemaVisual::ALTURA);

        const float alturaMenu =
            TemaVisual::ALTURA_MENU;

        const float y = altura - alturaMenu;

        const float larguraAba =
            largura / static_cast<float>(abas.size());

        componentes.retangulo(
            0, y, largura, alturaMenu,
            TemaVisual::FUNDO
        );

        componentes.retangulo(
            0, y, largura, 1.f,
            TemaVisual::BORDA
        );

        for (std::size_t i = 0; i < abas.size(); ++i) {
            const auto& aba = abas[i];

            bool selecionada =
                aba.tela == telaAtual;

            bool pressionada = componentes.botaoMenu(
                aba.titulo,
                texturas.icone(aba.icone),
                i * larguraAba,
                y + 1.f,
                larguraAba,
                alturaMenu - 1.f,
                selecionada,
                clicou
            );

            if (pressionada)
                navegar(aba.tela);
        }
    }

    void desenharTransicao(
        ComponentesVisuais& componentes
    ) const {
        float progresso = progressoTransicao();

        if (progresso >= 1.f)
            return;

        auto opacidade =
            static_cast<std::uint8_t>(
                110.f * (1.f - progresso)
            );

        componentes.retangulo(
            0,
            TemaVisual::ALTURA_CABECALHO,
            static_cast<float>(TemaVisual::LARGURA),
            TemaVisual::ALTURA
                - TemaVisual::ALTURA_CABECALHO
                - TemaVisual::ALTURA_MENU,
            sf::Color(0, 0, 0, opacidade)
        );
    }
};

#endif
