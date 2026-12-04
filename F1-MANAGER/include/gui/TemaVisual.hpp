
#ifndef TEMA_VISUAL_HPP
#define TEMA_VISUAL_HPP

#include <SFML/Graphics.hpp>

namespace TemaVisual {

    // Dimensoes da interface.
    inline constexpr unsigned int LARGURA = 1280;
    inline constexpr unsigned int ALTURA = 800;

    inline constexpr float ALTURA_CABECALHO = 65.f;
    inline constexpr float ALTURA_MENU = 76.f;
    inline constexpr float MARGEM = 20.f;
    inline constexpr float ESPACAMENTO = 12.f;

    // Identidade visual Mercedes.
    inline const sf::Color FUNDO{12, 16, 20};
    inline const sf::Color PAINEL{25, 31, 38, 235};
    inline const sf::Color CARD{37, 44, 52, 240};
    inline const sf::Color BORDA{64, 73, 82};

    inline const sf::Color PETRONAS{0, 181, 164};
    inline const sf::Color PETRONAS_CLARO{32, 210, 191};
    inline const sf::Color PRATA{196, 204, 211};

    // Textos e informacoes.
    inline const sf::Color TEXTO{245, 246, 248};
    inline const sf::Color TEXTO_SECUNDARIO{159, 170, 181};
    inline const sf::Color TEXTO_INATIVO{105, 115, 125};

    // Indicadores financeiros e operacionais.
    inline const sf::Color POSITIVO{66, 199, 128};
    inline const sf::Color NEGATIVO{228, 81, 81};
    inline const sf::Color ALERTA{240, 180, 76};
    inline const sf::Color INFORMACAO{75, 145, 225};

    // Estados dos componentes interativos.
    inline const sf::Color BOTAO{37, 44, 52};
    inline const sf::Color BOTAO_HOVER{53, 65, 75};
    inline const sf::Color BOTAO_ATIVO{0, 181, 164};
    inline const sf::Color BOTAO_DESABILITADO{29, 34, 40};

    // Camadas sobre os fundos fotograficos.
    inline const sf::Color SOBREPOSICAO{0, 0, 0, 155};
    inline const sf::Color SOMBRA{0, 0, 0, 90};
    inline const sf::Color SILHUETA{255, 255, 255, 35};

    // Hierarquia tipografica.
    inline constexpr unsigned int FONTE_TITULO = 32;
    inline constexpr unsigned int FONTE_SUBTITULO = 24;
    inline constexpr unsigned int FONTE_CARD = 20;
    inline constexpr unsigned int FONTE_TEXTO = 17;
    inline constexpr unsigned int FONTE_PEQUENA = 13;
    inline constexpr unsigned int FONTE_MENU = 14;

    // Dimensoes dos recursos graficos.
    inline constexpr float TAMANHO_ICONE = 25.f;
    inline constexpr float TAMANHO_BANDEIRA = 28.f;
    inline constexpr float TAMANHO_LOGO = 38.f;
    inline constexpr float RAIO_CARD = 4.f;

    // Duracao das animacoes em segundos.
    inline constexpr float TRANSICAO_TELA = 0.25f;
    inline constexpr float TRANSICAO_FUNDO = 0.45f;
    inline constexpr float ANIMACAO_BOTAO = 0.15f;

    inline constexpr const char* FONTE_PRINCIPAL =
        "assets/fonts/BarlowCondensed-Regular.ttf";

    inline constexpr const char* FONTE_DESTAQUE =
        "assets/fonts/BarlowCondensed-Bold.ttf";
}

#endif
