#ifndef GERADOR_HPP
#define GERADOR_HPP

#include <fstream>
#include <string>

class Gerador {
    public:
        int gerarNumero(int min, int max);
        std::string gerarNome();
        std::string gerarEspecialidade();

        void registrarFuncionario(std::ofstream& input, std::ofstream& descricaoInput, int cargo);
        
        void gerarSequencia(std::ofstream& input, std::ofstream &descricaoInput);
        void gerarSequenciaAleatoria(std::ofstream& input, std::ofstream& descricaoInput);
};
#endif