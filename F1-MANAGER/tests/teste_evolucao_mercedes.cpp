
#include "Campeonato.hpp"
#include "EvolucaoMercedes.hpp"
#include "Persistencia.hpp"
#include "SimuladorDesempenho.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

int main() {
    Campeonato c(2026);
    c.carregarDadosPredefinidos();

    EvolucaoMercedes historico;

    assert(historico.quantidade() == 0);
    assert(!historico.registrar(c));

    auto* piloto = c.getMercedes().listarPilotos().at(0);

    const double forca =
        piloto->getCarro().calcularDesempenho();

    const bool compra = c.getMercedes().melhorarCarro(
        piloto->getId(),
        "motor",
        2.0,
        500000.0,
        c.getCorrida(0).getData()
    );

    assert(compra);

    assert(
        piloto->getCarro().calcularDesempenho() > forca
    );

    SimuladorDesempenho sim(7);

    c.simularEtapa(sim);

    assert(historico.registrar(c));
    assert(!historico.registrar(c));
    assert(historico.quantidade() == 1);

    assert(
        historico.relatorio().find("GP 1 - Albert Park")
        != std::string::npos
    );

    const auto base =
        std::filesystem::temp_directory_path();

    const auto arquivoEvolucao =
        base / "f1_evolucao_passo7_teste.txt";

    const auto arquivoSave =
        base / "f1_save_passo7_teste.txt";

    Persistencia::salvar(
        c,
        sim,
        arquivoSave.string()
    );

    historico.salvar(
        c,
        arquivoEvolucao.string()
    );

    // Restaura a partida.
    Campeonato novo(2026);
    novo.carregarDadosPredefinidos();

    SimuladorDesempenho simNovo(8);

    Persistencia::carregar(
        novo,
        simNovo,
        arquivoSave.string()
    );

    EvolucaoMercedes historicoNovo;

    assert(
        historicoNovo.carregar(
            novo,
            arquivoEvolucao.string()
        )
    );

    assert(historicoNovo.quantidade() == 1);

    assert(
        historicoNovo.relatorio() ==
        historico.relatorio()
    );

    // Segunda corrida.
    novo.avancarEtapa();
    novo.simularEtapa(simNovo);

    assert(historicoNovo.registrar(novo));
    assert(historicoNovo.quantidade() == 2);

    // Um historico de outra partida nao deve ser aceito.
    Campeonato vazia(2026);
    vazia.carregarDadosPredefinidos();

    bool falhou = false;

    try {
        historicoNovo.carregar(
            vazia,
            arquivoEvolucao.string()
        );
    }
    catch (const std::runtime_error&) {
        falhou = true;
    }

    assert(falhou);
    assert(historicoNovo.quantidade() == 2);

    std::filesystem::remove(arquivoEvolucao);
    std::filesystem::remove(arquivoSave);

    return 0;
}
