
#ifndef SIMULADOR_DESEMPENHO_HPP
#define SIMULADOR_DESEMPENHO_HPP

#include "clima.hpp"
#include "corrida.hpp"
#include "carro.hpp"
#include "piloto.hpp"
#include "HistoricoF1.hpp"

#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>

// Parametros de simulacao.
// Sao regras do jogo, nao dados oficiais da Formula 1.
struct ConfiguracaoSimulacao {

    // Desvio proporcional dos tempos de cada volta.
    double variacaoVolta = 0.007;

    // Chance de falha por volta para carro com qualidade 100.
    double probabilidadeFalhaBase = 0.0004;

    // Unidade didatica de combustivel consumida por km.
    double consumoPorKm = 0.25;
};

class SimuladorDesempenho {
private:
    // Gerador de numeros pseudoaleatorios.
    // Com uma semente fixa, podemos reproduzir os testes.
    std::mt19937 _gerador;

    ConfiguracaoSimulacao _config;

    // Ajustes pequenos calculados a partir dos GPs de 2022 a 2025.
    // Na ausencia de historico, os mapas ficam vazios.
    std::unordered_map<std::string, double> _ajustesPilotos;
    std::unordered_map<std::string, double> _ajustesEquipes;

public:
    explicit SimuladorDesempenho(
        std::uint32_t semente = std::random_device{}(),
        ConfiguracaoSimulacao config = {}
    );

    // Aplica estatisticas anteriores sem mudar os atributos originais.
    // Os pilotos sao comparados com colegas da mesma equipe em cada GP.
    void configurarHistorico(const BancoHistoricoF1& historico);

    // Retorna um indice de desempenho de 0 a 100.
    // Nao altera o piloto ou o carro.
    double calcularDesempenho(
        const Piloto& piloto,
        const Carro& carro,
        Clima clima
    ) const;

    // Executa o GP e registra classificacao e pontuacao.
    // A corrida deve estar no estado NAO_INICIADA.
    // Bonus sao usados apenas nesta corrida; os atributos dos pilotos nao mudam.
    void simularCorrida(
        Corrida& corrida,
        const std::unordered_map<const Piloto*, double>& bonusPorPiloto = {}
    );
};

#endif
