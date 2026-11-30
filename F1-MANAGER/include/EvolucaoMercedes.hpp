
#ifndef EVOLUCAO_MERCEDES_HPP
#define EVOLUCAO_MERCEDES_HPP

#include <cstddef>
#include <string>
#include <vector>

class Campeonato;

// Foto da garagem e do resultado de um piloto apos determinado GP.
struct FotoCarro {
    std::string id;
    std::string nome;
    int colocacao = 0;
    int pontos = 0;
    double desempenho = 0.0;
    double condicao = 0.0;
    double motor = 0.0;
    double freio = 0.0;
    double suspensao = 0.0;
    double chassi = 0.0;
};

struct FotoGP {
    std::size_t etapa = 0;
    std::string data;
    std::string circuito;
    double saldo = 0.0;
    std::vector<FotoCarro> carros;
};

// Historico separado do save F1SAVE 2.
class EvolucaoMercedes {
private:
    std::vector<FotoGP> _historico;

public:
    // Registra o GP atual uma unica vez, apos a simulacao.
    bool registrar(const Campeonato& campeonato);

    std::size_t quantidade() const;

    std::string relatorio() const;

    void salvar(
        const Campeonato& campeonato,
        const std::string& caminho =
            "data/gerenciamento/evolucao.txt"
    ) const;

    // Arquivo ausente: limpa o historico e retorna false.
    // Arquivo invalido: lanca excecao sem alterar o historico.
    bool carregar(
        const Campeonato& campeonato,
        const std::string& caminho =
            "data/gerenciamento/evolucao.txt"
    );
};

#endif
