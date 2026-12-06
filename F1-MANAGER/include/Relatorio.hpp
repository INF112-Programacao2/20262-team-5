#ifndef RELATORIO_HPP
#define RELATORIO_HPP

#include <fstream>

#include "Financeiro.hpp"
//#include "Equipe.hpp"
//#include "Desempenho.hpp"
#include "Corrida.hpp"

class Relatorio {
    public:
        void exibirRelatorioFinanceiro(Financeiro financeiro, std::ofstream& output);
        void exibirRelatorioEquipe(/*Equipe equipe*/);
        void exibirRelatorioDesempenho(/*Desempenho desempenho??*/);
        void exibirRelatorioCorrida(Corrida corrida);
};

#endif