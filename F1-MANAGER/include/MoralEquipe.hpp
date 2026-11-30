
#ifndef MORAL_EQUIPE_HPP
#define MORAL_EQUIPE_HPP

#include <map>
#include <string>

class Campeonato;
class Corrida;
class Piloto;

// Controla a motivacao dos integrantes da Mercedes.
// A moral varia de 0 a 100.
class MoralEquipe {
private:
    std::map<std::string, int> _pilotos;
    std::map<std::string, int> _funcionarios;

    int _ultimoGpRegistrado = -1;
    int _ultimaReuniao = -1;

    static int limitar(int valor);

    void alterarPiloto(
        const std::string& id,
        int variacao
    );

    void alterarFuncionarios(int variacao);

    double mediaFuncionarios() const;

public:
    explicit MoralEquipe(const Campeonato& campeonato);

    // Inclui novos contratados sem reiniciar a moral existente.
    void sincronizar(const Campeonato& campeonato);

    // Modificador aplicado ao bonus estrategico da Mercedes.
    double bonusSimulacao(const Piloto& piloto) const;

    // Eventos de gerenciamento.
    void registrarMelhoria(const std::string& idPiloto);
    void registrarContratacao(const Campeonato& campeonato);
    void registrarPagamentoSalarios();

    // Atualizacao apos cada GP.
    void registrarResultado(
        const Campeonato& campeonato,
        const Corrida& corrida
    );

    // Uma reuniao antes de cada GP, com custo financeiro.
    bool realizarReuniao(Campeonato& campeonato);

    std::string relatorio(const Campeonato& campeonato) const;

    // Persistencia complementar ao F1SAVE 2.
    void salvar(
        const Campeonato& campeonato,
        const std::string& caminho =
            "data/gerenciamento/moral.txt"
    ) const;

    bool carregar(
        const Campeonato& campeonato,
        const std::string& caminho =
            "data/gerenciamento/moral.txt"
    );
};

#endif
