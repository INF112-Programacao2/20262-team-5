
#ifndef INTELIGENCIA_ESTRATEGICA_HPP
#define INTELIGENCIA_ESTRATEGICA_HPP

#include <cstddef>
#include <string>
#include <vector>

class Campeonato;
class SimuladorDesempenho;

struct SugestaoInvestimento {
    std::string idPiloto;
    std::string nomePiloto;
    std::string componente;

    double custo = 0.0;
    double incremento = 0.0;
    double ganhoEstimado = 0.0;
    double prioridade = 0.0;

    bool manutencao = false;
};

class InteligenciaEstrategica {
public:
    static std::vector<SugestaoInvestimento> recomendar(
        const Campeonato& campeonato,
        const SimuladorDesempenho& simulador
    );

    static std::string gerar(
        const Campeonato& campeonato,
        const SimuladorDesempenho& simulador
    );

    static bool aplicar(
        Campeonato& campeonato,
        const SimuladorDesempenho& simulador,
        std::size_t indice
    );

    static void exportar(
        const Campeonato& campeonato,
        const SimuladorDesempenho& simulador,
        const std::string& caminho
    );
};

#endif
