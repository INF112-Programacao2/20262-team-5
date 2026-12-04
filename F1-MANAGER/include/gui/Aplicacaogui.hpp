
#ifndef APLICACAO_GUI_HPP
#define APLICACAO_GUI_HPP

#include "Campeonato.hpp"
#include "EvolucaoMercedes.hpp"
#include "MoralEquipe.hpp"
#include "SimuladorDesempenho.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace gui {

enum class Tela {
    Inicio,
    Calendario,
    Garagem,
    Pilotos,
    Funcionarios,
    Financeiro,
    Classificacao
};

class AplicacaoGUI {
public:
    AplicacaoGUI();
    void executar();

private:
    struct Botao {
        sf::FloatRect area;
        std::function<void()> executar;
    };

    static constexpr unsigned LARGURA = 1280;
    static constexpr unsigned ALTURA = 720;

    sf::RenderWindow janela_;
    sf::Font fonte_;
    sf::Texture fotoRussell_;
    sf::Texture fotoAntonelli_;
    bool fotoRussellCarregada_ = false;
    bool fotoAntonelliCarregada_ = false;
    std::array<sf::Texture, 7> icones_;
    std::array<bool, 7> iconesCarregados_{};
    sf::Texture logoF1_;
    bool logoF1Carregado_ = false;

    Campeonato campeonato_;
    SimuladorDesempenho simulador_;
    EvolucaoMercedes evolucao_;
    std::unique_ptr<MoralEquipe> moral_;

    Tela telaAtual_ = Tela::Inicio;
    std::size_t pilotoSelecionado_ = 0;
    std::string mensagem_ = "Pronto para gerenciar a temporada.";
    std::vector<Botao> botoes_;

    void carregarRecursos();
    void processarEventos();
    void desenhar();
    void desenharBarraSuperior();
    void desenharNavegacao();
    void desenharRodape();

    void desenharInicio();
    void desenharCalendario();
    void desenharGaragem();
    void desenharPilotos();
    void desenharFuncionarios();
    void desenharFinanceiro();
    void desenharClassificacao();

    void painel(float x, float y, float w, float h,
                sf::Color fundo, sf::Color borda = sf::Color::Transparent);
    void texto(const std::string& valor, float x, float y,
               unsigned tamanho = 18, sf::Color cor = sf::Color::White,
               bool negrito = false);
    void botao(const std::string& titulo, float x, float y,
               float w, float h, std::function<void()> acao,
               bool destaque = false);
    void foto(const sf::Texture& textura, bool carregada,
              float x, float y, float w, float h);

    void simularGP();
    void avancarEtapa();
    void melhorarMotor();
    void realizarManutencao();
    void pagarSalarios();
    void salvar();
    void carregar();
};

} // namespace gui

#endif
