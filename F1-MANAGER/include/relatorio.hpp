#ifndef RELATORIO_HPP
#define RELATORIO_HPP

#include <fstream>

#include "financeiro.hpp"
//#include "equipe.hpp"
//#include "desempenho.hpp"
#include "corrida.hpp"

class Relatorio {
    public:
        void exibirRelatorioFinanceiro(Financeiro financeiro, std::ofstream& output);
        void exibirRelatorioEquipe(/*Equipe equipe*/);
        void exibirRelatorioDesempenho(/*Desempenho desempenho??*/);
        void exibirRelatorioCorrida(Corrida corrida);
};

#endif