
#include "SimuladorDesempenho.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

Carro criarCarro() {
    return Carro(
        "Mercedes 2026", 2026, 160.0,
        f1::Motor(85.0), f1::Freio(85.0),
        f1::Suspensao(85.0), f1::Chassi(85.0)
    );
}

Piloto criarPiloto(const std::string& id) {
    return Piloto(
        "Piloto " + id, id, 25, criarCarro(),
        12, 1000.0, 0.0, 85.0, 85.0
    );
}

Resultado resultadoDo(const Corrida& corrida, const std::string& id) {
    for (const Resultado& resultado : corrida.getResultados()) {
        if (resultado.getPiloto().getId() == id) {
            return resultado;
        }
    }
    throw std::logic_error("Piloto nao encontrado.");
}

ConfiguracaoSimulacao semAleatoriedade() {
    ConfiguracaoSimulacao config;
    config.variacaoVolta = 0.0;
    config.probabilidadeFalhaBase = 0.0;
    config.consumoPorKm = 0.0;
    return config;
}

void testarPitStops() {
    Piloto a = criarPiloto("63");
    Piloto b = criarPiloto("12");
    Corrida gp(
        "2026-11-29", Circuito("Interlagos", "Brasil", 4.309, 15),
        1, 20
    );
    gp.adicionarPiloto(a);
    gp.adicionarPiloto(b);

    SimuladorDesempenho simulador(42, semAleatoriedade());
    simulador.definirEstrategia(
        "63", {CompostoPneu::MACIO, CompostoPneu::MEDIO, 9}
    );
    simulador.definirEstrategia(
        "12", {CompostoPneu::DURO, CompostoPneu::MEDIO, 9}
    );
    simulador.simularCorrida(gp);

    const Resultado ra = resultadoDo(gp, "63");
    const Resultado rb = resultadoDo(gp, "12");

    assert(ra.getCompletouCorrida());
    assert(rb.getCompletouCorrida());
    assert(ra.getOcorrencia().find("1 pit stop(s)") != std::string::npos);
    assert(rb.getOcorrencia().find("1 pit stop(s)") != std::string::npos);
    assert(std::abs(ra.getTempo() - rb.getTempo()) > 0.01);

    // O planejamento nao consome combustivel ou condicao do carro cadastrado.
    assert(a.getCarro().getCombustivel() == 160.0);
    assert(a.getCarro().getCondicao() == 100.0);
}

void testarChuva() {
    Piloto a = criarPiloto("63");
    Piloto b = criarPiloto("12");
    Corrida gp(
        "2026-11-29", Circuito("Interlagos", "Brasil", 4.309, 15),
        3, 15
    );
    gp.adicionarPiloto(a);
    gp.adicionarPiloto(b);

    SimuladorDesempenho simulador(42, semAleatoriedade());
    simulador.definirEstrategia(
        "63", {CompostoPneu::CHUVA, CompostoPneu::CHUVA, 0}
    );
    simulador.definirEstrategia(
        "12", {CompostoPneu::MEDIO, CompostoPneu::MEDIO, 0}
    );
    simulador.simularCorrida(gp);

    assert(resultadoDo(gp, "63").getTempo() <
           resultadoDo(gp, "12").getTempo());
    assert(resultadoDo(gp, "63").getOcorrencia().find("0 pit stop(s)") !=
           std::string::npos);
}

void testarValidacao() {
    Piloto a = criarPiloto("63");
    Piloto b = criarPiloto("12");
    Corrida gp(
        "2026-11-29", Circuito("Interlagos", "Brasil", 4.309, 15),
        1, 10
    );
    gp.adicionarPiloto(a);
    gp.adicionarPiloto(b);

    SimuladorDesempenho simulador(42, semAleatoriedade());
    simulador.definirEstrategia(
        "63", {CompostoPneu::MACIO, CompostoPneu::DURO, 10}
    );

    bool recusou = false;
    try {
        simulador.simularCorrida(gp);
    }
    catch (const std::invalid_argument&) {
        recusou = true;
    }

    assert(recusou);
    assert(gp.getEstado() == EstadoCorrida::NAO_INICIADA);

    simulador.limparEstrategias();
    simulador.definirEstrategia(
        "63", {CompostoPneu::MEDIO, CompostoPneu::MEDIO, 5}
    );
    recusou = false;
    try {
        simulador.simularCorrida(gp);
    }
    catch (const std::invalid_argument&) {
        recusou = true;
    }
    assert(recusou);
    assert(gp.getEstado() == EstadoCorrida::NAO_INICIADA);

    simulador.limparEstrategias();
    simulador.simularCorrida(gp);
    assert(gp.getEstado() == EstadoCorrida::FINALIZADA);
}

void testarDesgasteExcessivo() {
    Piloto a = criarPiloto("63");
    Piloto b = criarPiloto("12");
    Corrida gp(
        "2026-11-29", Circuito("Interlagos", "Brasil", 4.309, 15),
        1, 50
    );
    gp.adicionarPiloto(a);
    gp.adicionarPiloto(b);

    SimuladorDesempenho simulador(42, semAleatoriedade());
    simulador.definirEstrategia(
        "63", {CompostoPneu::MACIO, CompostoPneu::DURO, 15}
    );
    simulador.simularCorrida(gp);

    const std::string descricao = resultadoDo(gp, "63").getOcorrencia();
    const std::size_t separador = descricao.find(" | ");
    assert(separador != std::string::npos);
    const int paradas = std::stoi(descricao.substr(separador + 3));
    assert(paradas >= 2);
}

} // namespace

int main() {
    testarPitStops();
    testarChuva();
    testarValidacao();
    testarDesgasteExcessivo();
    std::cout << "TESTE ESTRATEGIA DE PNEUS: OK\n";
}
