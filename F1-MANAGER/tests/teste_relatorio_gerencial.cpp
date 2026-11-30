
#include "Campeonato.hpp"
#include "RelatorioGerencial.hpp"
#include "Persistencia.hpp"
#include "SimuladorDesempenho.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    Campeonato campeonato(2026);
    campeonato.carregarDadosPredefinidos();

    const std::string vazio = RelatorioGerencial::gerar(campeonato);
    assert(vazio.find("RELATORIO GERENCIAL") != std::string::npos);
    assert(vazio.find("Nenhum GP foi concluido.") != std::string::npos);
    assert(vazio.find("Gastos com melhorias: R$ 0.00") != std::string::npos);

    auto& mercedes = campeonato.getMercedes();
    const auto pilotos = mercedes.listarPilotos();
    assert(!pilotos.empty());

    const bool melhorou = mercedes.melhorarCarro(
        pilotos.front()->getId(),
        "motor",
        2.0,
        500000.0,
        campeonato.getCorrida(0).getData()
    );
    assert(melhorou);

    const std::string gasto = RelatorioGerencial::gerar(campeonato);
    assert(gasto.find("Gastos com melhorias: R$ 500000.00") != std::string::npos);
    assert(gasto.find("Transacoes registradas: 1") != std::string::npos);

    const std::filesystem::path caminho =
        std::filesystem::temp_directory_path() /
        "f1_relatorio_gerencial_teste.txt";

    RelatorioGerencial::exportar(campeonato, caminho.string());

    std::ifstream arquivo(caminho);
    assert(arquivo.is_open());

    std::string linha;
    std::getline(arquivo, linha);

    assert(linha == "RELATORIO GERENCIAL - MERCEDES F1 MANAGER");

    arquivo.close();
    std::filesystem::remove(caminho);

    // Teste de persistencia.
    SimuladorDesempenho simulador(7);

    const std::filesystem::path caminhoSave =
        std::filesystem::temp_directory_path() /
        "f1_relatorio_teste_save.txt";

    Persistencia::salvar(
        campeonato,
        simulador,
        caminhoSave.string()
    );

    Campeonato restaurado(2026);
    restaurado.carregarDadosPredefinidos();

    SimuladorDesempenho simuladorRestaurado(11);

    Persistencia::carregar(
        restaurado,
        simuladorRestaurado,
        caminhoSave.string()
    );

    const std::string depois =
        RelatorioGerencial::gerar(restaurado);

    assert(
        depois.find("Gastos com melhorias: R$ 500000.00")
        != std::string::npos
    );

    std::filesystem::remove(caminhoSave);

    // Teste de resultados de uma corrida.
    restaurado.simularEtapa(simuladorRestaurado);

    const std::string depoisGP =
        RelatorioGerencial::gerar(restaurado);

    assert(
        depoisGP.find("GPs disputados: 1 de 24")
        != std::string::npos
    );

    assert(
        depoisGP.find("Pontos Mercedes no GP:")
        != std::string::npos
    );

    assert(
        restaurado.getMercedes()
            .getFinanceiro()
            .quantidadeTransacoes() == 1
    );

    return 0;
}
