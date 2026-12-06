
#ifndef COMPONENTES_VISUAIS_HPP
#define COMPONENTES_VISUAIS_HPP

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <string>

#include "TemaVisual.hpp"

class ComponentesVisuais {
private:
    sf::RenderWindow& janela;

    const sf::Font& fontePrincipal;
    const sf::Font& fonteDestaque;

public:
    ComponentesVisuais(
        sf::RenderWindow& janela,
        const sf::Font& fontePrincipal,
        const sf::Font& fonteDestaque
    ) : janela(janela),
        fontePrincipal(fontePrincipal),
        fonteDestaque(fonteDestaque) {}

    void retangulo(
        float x, float y,
        float largura, float altura,
        sf::Color cor
    ) {
        sf::RectangleShape forma({largura, altura});

        forma.setPosition({x, y});
        forma.setFillColor(cor);

        janela.draw(forma);
    }

    void texto(
        const std::string& conteudo,
        float x, float y,
        unsigned int tamanho = 17,
        sf::Color cor = TemaVisual::TEXTO,
        bool destaque = false
    ) {
        const sf::Font& fonte = destaque
            ? fonteDestaque
            : fontePrincipal;

        sf::Text elemento(fonte, conteudo, tamanho);

        elemento.setPosition({x, y});
        elemento.setFillColor(cor);

        janela.draw(elemento);
    }

    void textoCentralizado(
        const std::string& conteudo,
        float x, float y,
        float largura, float altura,
        unsigned int tamanho,
        sf::Color cor,
        bool destaque = false
    ) {
        const sf::Font& fonte = destaque
            ? fonteDestaque
            : fontePrincipal;

        sf::Text elemento(fonte, conteudo, tamanho);

        const auto limites = elemento.getLocalBounds();

        elemento.setOrigin({
            limites.position.x + limites.size.x / 2.f,
            limites.position.y + limites.size.y / 2.f
        });

        elemento.setPosition({
            x + largura / 2.f,
            y + altura / 2.f
        });

        elemento.setFillColor(cor);

        janela.draw(elemento);
    }

    void painel(
        float x, float y,
        float largura, float altura,
        const std::string& titulo = ""
    ) {
        retangulo(
            x, y, largura, altura,
            TemaVisual::PAINEL
        );

        if (!titulo.empty()) {
            texto(
                titulo,
                x + 16.f,
                y + 10.f,
                22,
                TemaVisual::TEXTO,
                true
            );

            retangulo(
                x + 16.f,
                y + 44.f,
                largura - 32.f,
                1.f,
                TemaVisual::BORDA
            );
        }
    }

    void imagem(
        const sf::Texture* textura,
        float x, float y,
        float largura, float altura,
        sf::Color cor = sf::Color::White
    ) {
        if (!textura || largura <= 0 || altura <= 0)
            return;

        const auto tamanho = textura->getSize();

        if (tamanho.x == 0 || tamanho.y == 0)
            return;

        sf::Sprite sprite(*textura);

        // Preserva as proporcoes da imagem.
        float escala = std::min(
            largura / tamanho.x,
            altura / tamanho.y
        );

        float larguraFinal = tamanho.x * escala;
        float alturaFinal = tamanho.y * escala;

        sprite.setScale({escala, escala});

        sprite.setPosition({
            x + (largura - larguraFinal) / 2.f,
            y + (altura - alturaFinal) / 2.f
        });

        sprite.setColor(cor);

        janela.draw(sprite);
    }

    void fundo(
        const sf::Texture* textura,
        float largura,
        float altura
    ) {
        retangulo(
            0, 0, largura, altura,
            TemaVisual::FUNDO
        );

        if (!textura)
            return;

        const auto tamanho = textura->getSize();

        if (tamanho.x == 0 || tamanho.y == 0)
            return;

        sf::Sprite sprite(*textura);

        // Preenche a janela sem deformar a fotografia.
        float escala = std::max(
            largura / tamanho.x,
            altura / tamanho.y
        );

        sprite.setScale({escala, escala});

        sprite.setPosition({
            (largura - tamanho.x * escala) / 2.f,
            (altura - tamanho.y * escala) / 2.f
        });

        janela.draw(sprite);

        retangulo(
            0, 0, largura, altura,
            TemaVisual::SOBREPOSICAO
        );
    }

    bool mouseSobre(
        float x, float y,
        float largura, float altura
    ) const {
        auto posicao = janela.mapPixelToCoords(
            sf::Mouse::getPosition(janela)
        );

        sf::FloatRect area(
            {x, y},
            {largura, altura}
        );

        return area.contains(posicao);
    }

    bool botao(
        const std::string& titulo,
        float x, float y,
        float largura, float altura,
        bool clicou,
        bool principal = false,
        bool habilitado = true
    ) {
        bool hover = habilitado && mouseSobre(
            x, y, largura, altura
        );

        sf::Color cor = TemaVisual::BOTAO;

        if (!habilitado) {
            cor = TemaVisual::BOTAO_DESABILITADO;
        } else if (principal) {
            cor = hover
                ? TemaVisual::PETRONAS_CLARO
                : TemaVisual::PETRONAS;
        } else if (hover) {
            cor = TemaVisual::BOTAO_HOVER;
        }

        retangulo(x, y, largura, altura, cor);

        sf::Color corTexto = TemaVisual::TEXTO;

        if (!habilitado) {
            corTexto = TemaVisual::TEXTO_INATIVO;
        } else if (principal) {
            corTexto = TemaVisual::FUNDO;
        }

        textoCentralizado(
            titulo,
            x, y, largura, altura,
            18,
            corTexto,
            true
        );

        return habilitado && hover && clicou;
    }

    bool botaoMenu(
        const std::string& titulo,
        const sf::Texture* icone,
        float x, float y,
        float largura, float altura,
        bool selecionado,
        bool clicou
    ) {
        bool hover = mouseSobre(
            x, y, largura, altura
        );

        sf::Color cor = TemaVisual::PRATA;

        if (selecionado) {
            cor = TemaVisual::PETRONAS;

            retangulo(
                x, y, largura, altura,
                TemaVisual::CARD
            );

            retangulo(
                x, y, largura, 3.f,
                TemaVisual::PETRONAS
            );
        } else if (hover) {
            retangulo(
                x, y, largura, altura,
                TemaVisual::BOTAO_HOVER
            );

            cor = TemaVisual::TEXTO;
        }

        imagem(
            icone,
            x + (largura - 27.f) / 2.f,
            y + 10.f,
            27.f, 27.f,
            cor
        );

        textoCentralizado(
            titulo,
            x, y + 40.f,
            largura, altura - 40.f,
            15,
            cor,
            selecionado
        );

        return hover && clicou;
    }

    void barraProgresso(
        float x, float y,
        float largura, float altura,
        float progresso,
        sf::Color cor = TemaVisual::PETRONAS
    ) {
        progresso = std::clamp(
            progresso, 0.f, 1.f
        );

        retangulo(
            x, y, largura, altura,
            TemaVisual::CARD
        );

        retangulo(
            x, y,
            largura * progresso,
            altura,
            cor
        );
    }

    void indicador(
        const std::string& titulo,
        const std::string& valor,
        float x, float y,
        float largura, float altura,
        sf::Color cor = TemaVisual::TEXTO
    ) {
        painel(x, y, largura, altura);

        texto(
            titulo,
            x + 14.f,
            y + 10.f,
            16,
            TemaVisual::TEXTO_SECUNDARIO
        );

        texto(
            valor,
            x + 14.f,
            y + 34.f,
            32,
            cor,
            true
        );
    }
};

#endif
