#ifndef GERADOR_HPP
#define GERADOR_HPP

#include <fstream>

class Gerador {
    public:
        int gerarNumero(int min, int max);
        void gerarSequencia(std::ofstream& input, std::ofstream &descricaoInput);
};

#endif