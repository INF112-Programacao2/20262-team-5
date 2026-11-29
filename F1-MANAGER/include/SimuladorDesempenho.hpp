
#ifndef SIMULADOR_DESEMPENHO_HPP
#define SIMULADOR_DESEMPENHO_HPP

#include "clima.hpp"
#include "corrida.hpp"
#include "carro.hpp"
#include "piloto.hpp"
#include "HistoricoF1.hpp"

#include <cstdint>
#include <iosfwd>
#include <random>
#include <string>
#include <unordered_map>

// Valores simplificados para o jogo, nao especificacoes oficiais de pneus.
enum class CompostoPneu {
    MACIO = 1,
    MEDIO = 2,
    DURO = 3,
    INTERMEDIARIO = 4,
    CHUVA = 5
};

const char* nomeCompostoPneu(CompostoPneu composto);

// A troca ocorre depois de concluir a volta indicada.
// Uma voltaParada igual a zero indica nenhuma parada programada.
struct EstrategiaPneus {
    CompostoPneu inicial = CompostoPneu::MEDIO;
    CompostoPneu depois = CompostoPneu::DURO;
    int voltaParada = 0;
};

struct ConfiguracaoSimulacao {
    double variacaoVolta = 0.007;
    double probabilidadeFalhaBase = 0.0004;
    double consumoPorKm = 0.25;
};

class SimuladorDesempenho {
private:
    std::mt19937 _gerador;
    ConfiguracaoSimulacao _config;

    // Ajustes historicos, carregados apenas quando existe a base local.
    std::unordered_map<std::string, double> _ajustesPilotos;
    std::unordered_map<std::string, double> _ajustesEquipes;

    // Planejamento para o proximo GP. Limpo depois de cada corrida.
    std::unordered_map<std::string, EstrategiaPneus> _estrategiasPilotos;

public:
    explicit SimuladorDesempenho(
        std::uint32_t semente = std::random_device{}(),
        ConfiguracaoSimulacao config = {}
    );

    void configurarHistorico(const BancoHistoricoF1& historico);

    // Define pneus e volta de parada para um piloto no proximo GP.
    void definirEstrategia(
        const std::string& idPiloto,
        const EstrategiaPneus& estrategia
    );

    void limparEstrategias();

    // Exporta/importa seu proprio estado sem expor atributos privados.
    void salvarEstado(std::ostream& saida) const;
    void carregarEstado(std::istream& entrada);

    double calcularDesempenho(
        const Piloto& piloto,
        const Carro& carro,
        Clima clima
    ) const;

    void simularCorrida(
        Corrida& corrida,
        const std::unordered_map<const Piloto*, double>& bonusPorPiloto = {}
    );

    // Estado necessario para a persistencia F1SAVE 2.
    void salvarEstado(std::ostream& saida) const;
    void carregarEstado(std::istream& entrada);
};

#endif
