
#include "HistoricoF1.hpp"
#include "SimuladorDesempenho.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

Carro criarCarro(const std::string& modelo) {
    const double qualidade = 80.0;
    return Carro(
        modelo, 2026, 120.0,
        f1::Motor(qualidade),
        f1::Freio(qualidade),
        f1::Suspensao(qualidade),
        f1::Chassi(qualidade)
    );
}

void escreverDados(const std::filesystem::path& caminho) {
    std::ofstream arquivo(caminho);
    assert(arquivo);

    arquivo
        << "ano,rodada,gp_id,piloto_id,equipe_id,equipe_original,"
           "largada,chegada,situacao,voltas,pontos,qualificacao,motivo\n";

    for (int gp = 1; gp <= 6; ++gp) {
        const std::string inicio = "2025," + std::to_string(gp) +
                                   ",gp" + std::to_string(gp) + ",";

        arquivo << inicio
                << "63,mercedes,mercedes,1,1,CLASSIFICADO,20,25,1,\n";
        arquivo << inicio
                << "12,mercedes,mercedes,2,2,CLASSIFICADO,20,18,2,\n";
        arquivo << inicio
                << "1,mclaren,mclaren,6,6,CLASSIFICADO,20,8,6,\n";
        arquivo << inicio
                << "81,mclaren,mclaren,7,7,CLASSIFICADO,20,6,7,\n";
    }
}

} // namespace

int main() {
    const auto caminho = std::filesystem::temp_directory_path() /
                         "teste_calibracao_f1_2025.csv";
    escreverDados(caminho);

    BancoHistoricoF1 banco;
    banco.carregar(caminho.string());

    Piloto russell(
        "Russell", "63", 28, criarCarro("Mercedes 2026"),
        12, 1000.0, 0.0, 80.0, 80.0
    );
    Piloto antonelli(
        "Antonelli", "12", 20, criarCarro("Mercedes 2026"),
        12, 1000.0, 0.0, 80.0, 80.0
    );
    Piloto semHistorico(
        "Estreante", "41", 19, criarCarro("Cadillac 2026"),
        12, 1000.0, 0.0, 80.0, 80.0
    );

    const Carro cadillac = criarCarro("Cadillac 2026");
    const Carro mercedes = criarCarro("Mercedes 2026");

    SimuladorDesempenho normal(42);
    SimuladorDesempenho calibrado(42);
    calibrado.configurarHistorico(banco);

    const double desempenhoBase = normal.calcularDesempenho(
        russell, mercedes, Clima::SOL
    );
    assert(std::abs(desempenhoBase - normal.calcularDesempenho(
        antonelli, mercedes, Clima::SOL
    )) < 1e-9);

    // Russell vai melhor que o colega e recebe ajuste de piloto.
    assert(calibrado.calcularDesempenho(
        russell, mercedes, Clima::SOL
    ) > calibrado.calcularDesempenho(
        antonelli, mercedes, Clima::SOL
    ));

    // O mesmo piloto se beneficia do carro com historico mais forte.
    assert(calibrado.calcularDesempenho(
        russell, mercedes, Clima::SOL
    ) > calibrado.calcularDesempenho(
        russell, cadillac, Clima::SOL
    ));

    // Piloto e equipe sem registros mantem os atributos originais.
    assert(std::abs(calibrado.calcularDesempenho(
        semHistorico, cadillac, Clima::SOL
    ) - normal.calcularDesempenho(
        semHistorico, cadillac, Clima::SOL
    )) < 1e-9);

    // Os ajustes nao mudam habilidade nem o carro cadastrado.
    assert(russell.getHabilidade() == 80.0);
    assert(mercedes.calcularDesempenho() == 80.0);

    std::filesystem::remove(caminho);
    std::cout << "TESTE CALIBRACAO HISTORICA: OK\n";
    return 0;
}
