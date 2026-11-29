
#include "Campeonato.hpp"
#include "Persistencia.hpp"
#include "SimuladorDesempenho.hpp"
#include "funcionario.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

namespace fs = std::filesystem;

void contratarEquipeCompleta(EquipeControlavel& mercedes) {
    mercedes.cadastrarFuncionario(std::make_unique<Engenheiro>(
        "Ana Souza", "F1", 28, Contrato(12, 14000, 0), 0, "Aerodinamica"
    ));
    mercedes.cadastrarFuncionario(std::make_unique<Mecanico>(
        "Paulo Silva", "F2", 35, Contrato(12, 9000, 0), 2, 90
    ));
    mercedes.cadastrarFuncionario(std::make_unique<Estrategista>(
        "Maria Lima", "F3", 33, Contrato(12, 18000, 0), 3, 6
    ));
    mercedes.cadastrarFuncionario(std::make_unique<ChefeEquipe>(
        "Luca Costa", "F4", 40, Contrato(12, 24000, 0), 5, 9
    ));
}

void testarSalvarCarregar(const fs::path& caminho) {
    Campeonato original(2026);
    original.carregarDadosPredefinidos();
    SimuladorDesempenho simulador(42);
    EquipeControlavel& mercedes = original.getMercedes();

    contratarEquipeCompleta(mercedes);
    assert(mercedes.melhorarCarro("63", "motor", 2.0, 500000.0, "2026-03-08"));
    assert(mercedes.realizarManutencao("63", 1.0, 10000.0, "2026-03-08") == false);
    assert(mercedes.pagarFolhaMensal("2026-03"));
    assert(!mercedes.pagarFolhaMensal("2026-03"));

    original.simularEtapa(simulador);
    original.avancarEtapa();
    simulador.definirEstrategia("63", {CompostoPneu::MACIO, CompostoPneu::DURO, 10});
    const double saldo = mercedes.getFinanceiro().getSaldo();
    const double desempenho = mercedes.buscarPiloto("63")->getCarro().calcularDesempenho();
    const int pontos = mercedes.buscarPiloto("63")->getPontos();
    const std::size_t transacoes = mercedes.getFinanceiro().quantidadeTransacoes();

    Persistencia::salvar(original, simulador, caminho.string());
    assert(fs::exists(caminho));

    Campeonato carregado(2026);
    carregado.carregarDadosPredefinidos();
    SimuladorDesempenho simuladorCarregado(12345);
    Persistencia::carregar(carregado, simuladorCarregado, caminho.string());

    assert(carregado.getEtapaAtual() == 1);
    assert(carregado.quantidadeEtapas() == 24);
    assert(carregado.getCorrida(0).getEstado() == EstadoCorrida::FINALIZADA);
    assert(carregado.getCorrida(1).getEstado() == EstadoCorrida::NAO_INICIADA);
    assert(carregado.getCorrida(0).getResultados().size() == 22);
    assert(carregado.getMercedes().quantidadeFuncionarios() == 4);
    assert(carregado.getMercedes().folhaJaPaga("2026-03"));
    assert(!carregado.getMercedes().pagarFolhaMensal("2026-03"));
    assert(carregado.getMercedes().getFinanceiro().quantidadeTransacoes() == transacoes);
    assert(std::abs(carregado.getMercedes().getFinanceiro().getSaldo() - saldo) < 0.001);
    assert(std::abs(carregado.getMercedes().buscarPiloto("63")
                        ->getCarro().calcularDesempenho() - desempenho) < 1e-10);
    assert(carregado.getMercedes().buscarPiloto("63")->getPontos() == pontos);
    assert(dynamic_cast<const Engenheiro*>(carregado.getMercedes().buscarFuncionario("F1")));
    assert(dynamic_cast<const Mecanico*>(carregado.getMercedes().buscarFuncionario("F2")));
    assert(dynamic_cast<const Estrategista*>(carregado.getMercedes().buscarFuncionario("F3")));
    assert(dynamic_cast<const ChefeEquipe*>(carregado.getMercedes().buscarFuncionario("F4")));
    assert(Persistencia::idsFuncionariosMercedes(carregado).size() == 4);

    for (const Resultado& r : carregado.getCorrida(0).getResultados()) {
        bool encontrado = false;
        for (std::size_t i = 0; i < carregado.quantidadeEquipes(); ++i) {
            const Piloto* piloto = carregado.getEquipe(i).buscarPiloto(r.getPiloto().getId());
            if (piloto) {
                assert(piloto == &r.getPiloto());
                encontrado = true;
                break;
            }
        }
        assert(encontrado);
    }

    // Mesmo estado de PRNG e planos devem produzir o mesmo GP seguinte.
    original.simularEtapa(simulador);
    carregado.simularEtapa(simuladorCarregado);
    const auto& a = original.getCorrida(1).getResultados();
    const auto& b = carregado.getCorrida(1).getResultados();
    assert(a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        assert(a[i].getPiloto().getId() == b[i].getPiloto().getId());
        assert(a[i].getTempo() == b[i].getTempo());
        assert(a[i].getPontos() == b[i].getPontos());
        assert(a[i].getOcorrencia() == b[i].getOcorrencia());
    }

    // Arquivo corrompido nao modifica os dados carregados.
    const fs::path corrompido = caminho.string() + ".corrompido";
    { std::ofstream falha(corrompido); falha << "INVALIDO\n"; }
    const int pontosAntes = carregado.getMercedes().buscarPiloto("63")->getPontos();
    const std::size_t etapaAntes = carregado.getEtapaAtual();
    bool recusou = false;
    try {
        Persistencia::carregar(carregado, simuladorCarregado, corrompido.string());
    } catch (const std::exception&) {
        recusou = true;
    }
    assert(recusou);
    assert(carregado.getEtapaAtual() == etapaAntes);
    assert(carregado.getMercedes().buscarPiloto("63")->getPontos() == pontosAntes);
    fs::remove(corrompido);
}

void testarTemporadaFinalizada(const fs::path& caminho) {
    Campeonato completo(2026);
    completo.carregarDadosPredefinidos();
    SimuladorDesempenho sim(321);
    for (std::size_t i = 0; i < completo.quantidadeEtapas(); ++i) {
        completo.simularEtapa(sim);
        completo.avancarEtapa();
    }
    assert(completo.temporadaFinalizada());
    Persistencia::salvar(completo, sim, caminho.string());

    Campeonato recuperado(2026);
    recuperado.carregarDadosPredefinidos();
    SimuladorDesempenho segundo(0);
    Persistencia::carregar(recuperado, segundo, caminho.string());
    assert(recuperado.temporadaFinalizada());
    assert(recuperado.getEtapaAtual() == 24);
    assert(recuperado.getCorrida(23).getResultados().size() == 22);
    assert(recuperado.calcularClassificacao().pilotos[0].pontos ==
           completo.calcularClassificacao().pilotos[0].pontos);
}

} // namespace

int main() {
    const fs::path arquivo = fs::temp_directory_path() / "mercedes_teste_persistencia.txt";
    testarSalvarCarregar(arquivo);
    testarTemporadaFinalizada(arquivo);
    fs::remove(arquivo);
    std::cout << "TESTE PERSISTENCIA: OK\n";
}
