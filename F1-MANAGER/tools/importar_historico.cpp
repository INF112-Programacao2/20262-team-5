
#include "HistoricoF1.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        ResumoImportacaoF1 resumo =
            ImportadorHistoricoF1::importar();

        std::cout << "\nImportacao concluida!\n";
        std::cout << "GPs importados: "
                  << resumo.gps << '\n';

        std::cout << "Resultados importados: "
                  << resumo.resultados << '\n';

        std::cout
            << "Arquivo gerado: "
            << "data/historico/resultados_2022_2025.csv\n";

        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "Erro na importacao: "
                  << erro.what() << '\n';

        return 1;
    }
}
