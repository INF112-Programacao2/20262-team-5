
#include "HistoricoF1.hpp"

#include <array>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>

int main() {
    try {
        BancoHistoricoF1 banco;
        banco.carregar();

        const std::array<std::pair<int, std::size_t>, 4> temporadas = {{
            {2022, 22},
            {2023, 22},
            {2024, 24},
            {2025, 24}
        }};

        std::cout << "\n===== AUDITORIA HISTORICA =====\n";

        for (const auto& temporada : temporadas) {
            int ano = temporada.first;
            std::size_t esperado = temporada.second;

            std::size_t encontrado =
                banco.quantidadeGps(ano);

            std::cout << ano << ": "
                      << encontrado << " GPs\n";

            if (encontrado != esperado) {
                throw std::runtime_error(
                    "Quantidade de GPs incorreta"
                );
            }
        }

        if (banco.quantidadeGps() != 92) {
            throw std::runtime_error(
                "O historico deveria conter 92 GPs"
            );
        }

        ResumoHistorico mercedes =
            banco.resumirEquipe("mercedes");

        ResumoHistorico russell =
            banco.resumirPiloto("63");

        std::cout
            << "\nResultados individuais: "
            << banco.quantidadeResultados() << '\n';

        std::cout
            << "Mercedes: "
            << mercedes.pontos
            << " pontos historicos\n";

        std::cout
            << "George Russell: "
            << russell.vitorias
            << " vitorias\n";

        if (mercedes.gps == 0 || russell.gps == 0) {
            throw std::runtime_error(
                "Dados da Mercedes ou Russell ausentes"
            );
        }

        std::cout
            << "\nAUDITORIA HISTORICA: OK\n";

        return 0;
    } catch (const std::exception& erro) {
        std::cerr
            << "Falha na auditoria: "
            << erro.what() << '\n';

        return 1;
    }
}
