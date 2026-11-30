
#include "Campeonato.hpp"
#include "InteligenciaEstrategica.hpp"
#include "Persistencia.hpp"
#include "SimuladorDesempenho.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

int main() {
    Campeonato campeonato(2026);
    campeonato.carregarDadosPredefinidos();
    SimuladorDesempenho simulador(42);

    const double saldoInicial = campeonato.getMercedes()
                                    .getFinanceiro().getSaldo();
    const auto sugestoes = InteligenciaEstrategica::recomendar(
        campeonato, simulador
    );
    assert(!sugestoes.empty());
    assert(sugestoes.front().custo > 0.0);
    assert(sugestoes.front().ganhoEstimado > 0.0);

    const std::string relatorio = InteligenciaEstrategica::gerar(
        campeonato, simulador
    );
    assert(relatorio.find("INTELIGENCIA ESTRATEGICA") != std::string::npos);
    assert(relatorio.find("Albert Park") != std::string::npos);
    assert(relatorio.find("Russell") != std::string::npos);
    assert(relatorio.find("ranking teorico") != std::string::npos);
    assert(campeonato.getMercedes().getFinanceiro().getSaldo() == saldoInicial);

    const auto diretorio = std::filesystem::temp_directory_path();
    const auto caminhoRelatorio = diretorio / "f1_plano_estrategico_teste.txt";
    InteligenciaEstrategica::exportar(
        campeonato, simulador, caminhoRelatorio.string()
    );
    std::ifstream arquivo(caminhoRelatorio);
    assert(arquivo.good());
    const std::string exportado((std::istreambuf_iterator<char>(arquivo)),
                                 std::istreambuf_iterator<char>());
    assert(exportado == relatorio);
    arquivo.close();
    std::filesystem::remove(caminhoRelatorio);

    const double custo = sugestoes.front().custo;
    assert(InteligenciaEstrategica::aplicar(campeonato, simulador, 0));
    const double saldoDepois = campeonato.getMercedes()
                                    .getFinanceiro().getSaldo();
    assert(std::abs((saldoInicial - custo) - saldoDepois) < 0.01);
    assert(campeonato.getMercedes().getFinanceiro().quantidadeTransacoes() == 1);
    assert(!InteligenciaEstrategica::aplicar(campeonato, simulador, 9999));

    const auto caminhoSave = diretorio / "f1_passo8_estado_teste.txt";
    Persistencia::salvar(campeonato, simulador, caminhoSave.string());

    Campeonato recuperado(2026);
    recuperado.carregarDadosPredefinidos();
    SimuladorDesempenho simRecuperado(99);
    Persistencia::carregar(recuperado, simRecuperado, caminhoSave.string());
    assert(std::abs(recuperado.getMercedes().getFinanceiro().getSaldo()
                   - saldoDepois) < 0.01);
    std::filesystem::remove(caminhoSave);

    campeonato.simularEtapa(simulador);
    campeonato.avancarEtapa();
    const auto segundaEtapa = InteligenciaEstrategica::gerar(
        campeonato, simulador
    );
    assert(segundaEtapa.find("Shanghai") != std::string::npos);
    return 0;
}
