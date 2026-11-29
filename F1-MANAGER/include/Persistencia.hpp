
#ifndef PERSISTENCIA_HPP
#define PERSISTENCIA_HPP

#include <iosfwd>
#include <string>
#include <vector>

class Campeonato;
class Equipe;
class EquipeControlavel;
class Piloto;
class Corrida;
class SimuladorDesempenho;

// Guarda e recupera o estado do sistema em arquivo texto versionado.
// O carregamento e transacional: se houver erro, o estado atual permanece.
class Persistencia {
public:
    static void salvar(
        const Campeonato& campeonato,
        const SimuladorDesempenho& simulador,
        const std::string& caminho = "data/gerenciamento/estado.txt"
    );

    static void carregar(
        Campeonato& campeonato,
        SimuladorDesempenho& simulador,
        const std::string& caminho = "data/gerenciamento/estado.txt"
    );

    // Permite reconstruir o menu de funcionarios depois de carregar.
    static std::vector<std::string> idsFuncionariosMercedes(
        const Campeonato& campeonato
    );

private:
    static void escreverPiloto(std::ostream& saida, const Piloto& piloto);
    static Piloto lerPiloto(std::istream& entrada);
    static void escreverEquipe(std::ostream& saida, const Equipe& equipe);
    static void lerEquipe(std::istream& entrada, Equipe& equipe);
    static void escreverMercedes(std::ostream& saida, const EquipeControlavel& mercedes);
    static void lerMercedes(std::istream& entrada, EquipeControlavel& mercedes);
    static void escreverCorrida(std::ostream& saida, const Corrida& corrida);
    static void lerCorrida(std::istream& entrada, Corrida& corrida, Campeonato& campeonato);
    static void escreverSimulador(std::ostream& saida, const SimuladorDesempenho& simulador);
    static void lerSimulador(std::istream& entrada, SimuladorDesempenho& simulador,
                             const Campeonato& campeonato);
};

#endif
