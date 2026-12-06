
#include "InteligenciaEstrategica.hpp"

#include "Campeonato.hpp"
#include "SimuladorDesempenho.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

struct TipoMelhoria {
    const char* componente;
    double custo;
    double incremento;
};

constexpr std::array<TipoMelhoria, 4> MELHORIAS{{
    {"motor", 500000.0, 2.0},
    {"freio", 250000.0, 2.0},
    {"suspensao", 300000.0, 2.0},
    {"chassi", 400000.0, 2.0}
}};

struct IndicePiloto {
    const Piloto* piloto;
    std::string equipe;
    double indice;
};

const Corrida* proximoGP(const Campeonato& campeonato) {
    for (std::size_t i = campeonato.getEtapaAtual();
         i < campeonato.quantidadeEtapas(); ++i) {
        const Corrida& gp = campeonato.getCorrida(i);
        if (gp.getEstado() == EstadoCorrida::NAO_INICIADA) {
            return &gp;
        }
    }
    return nullptr;
}

// Avalia o desempenho na formula real do simulador, sem aleatoriedade.
double indice(const Piloto& piloto,
              const Carro& carro,
              const Corrida& gp,
              const SimuladorDesempenho& simulador) {
    return simulador.calcularDesempenho(
        piloto, carro, converterClima(gp.getClima())
    );
}

// Os fatores de pista afetam a prioridade consultiva, nao a fisica do jogo.
double relevanciaCircuito(const Corrida& gp,
                         const std::string& componente) {
    Circuito pista = gp.getCircuito();
    const double densidade = static_cast<double>(pista.getCurvas()) /
                            std::max(1.0, pista.getExtensao());
    const bool curvas = densidade >= 3.2;
    const bool chuva = gp.getClima() == 3;

    if (componente == "motor") {
        return curvas ? 0.90 : 1.15;
    }
    if (componente == "freio") {
        return curvas ? 1.20 : 0.95;
    }
    if (componente == "suspensao") {
        return chuva ? 1.20 : (curvas ? 1.15 : 1.0);
    }
    if (componente == "chassi") {
        return chuva ? 1.15 : 1.0;
    }
    return 1.0;
}

double reservaMinima(const EquipeControlavel& mercedes) {
    return std::max(
        0.10 * mercedes.getFinanceiro().getOrcamento(),
        3.0 * mercedes.folhaSalarialMensal()
    );
}

std::vector<IndicePiloto> classificar(
    const Campeonato& campeonato,
    const Corrida& gp,
    const SimuladorDesempenho& simulador
) {
    std::vector<IndicePiloto> grid;
    for (std::size_t i = 0; i < campeonato.quantidadeEquipes(); ++i) {
        const Equipe& equipe = campeonato.getEquipe(i);
        for (const Piloto* piloto : equipe.listarPilotos()) {
            grid.push_back({piloto, equipe.getNome(),
                            indice(*piloto, piloto->getCarro(), gp, simulador)});
        }
    }
    std::stable_sort(grid.begin(), grid.end(),
        [](const IndicePiloto& a, const IndicePiloto& b) {
            if (a.indice != b.indice) return a.indice > b.indice;
            return a.piloto->getId() < b.piloto->getId();
        });
    return grid;
}

std::string nomeClima(int valor) {
    switch (valor) {
        case 1: return "Sol";
        case 2: return "Nublado";
        case 3: return "Chuva";
        default: return "Desconhecido";
    }
}

std::string pneusSugeridos(const Corrida& gp) {
    if (gp.getClima() == 3) {
        return "Chuva; acompanhar o desgaste e avaliar parada intermediaria.";
    }
    if (gp.getQtdVoltas() < 2) {
        return "Prova curta: usar a estrategia permitida para esta duracao.";
    }
    Circuito pista = gp.getCircuito();
    const double densidade = pista.getCurvas() /
                            std::max(1.0, pista.getExtensao());
    if (densidade >= 3.2) {
        return "Medio -> Duro, parada perto da metade (opcao 15).";
    }
    return "Macio -> Medio, parada por volta de 40% da prova (opcao 15).";
}

} // namespace

std::vector<SugestaoInvestimento> InteligenciaEstrategica::recomendar(
    const Campeonato& campeonato,
    const SimuladorDesempenho& simulador
) {
    const Corrida* gp = proximoGP(campeonato);
    std::vector<SugestaoInvestimento> sugestoes;
    if (gp == nullptr) return sugestoes;

    const EquipeControlavel& mercedes = campeonato.getMercedes();
    const double saldo = mercedes.getFinanceiro().getSaldo();
    const double reserva = reservaMinima(mercedes);

    for (const Piloto* piloto : mercedes.listarPilotos()) {
        const Carro& atual = piloto->getCarro();
        const double antes = indice(*piloto, atual, *gp, simulador);

        for (const TipoMelhoria& tipo : MELHORIAS) {
            if (saldo - tipo.custo < reserva) continue;
            Carro hipotetico = atual;
            hipotetico.melhorarComponente(tipo.componente, tipo.incremento);
            const double ganho = indice(*piloto, hipotetico, *gp, simulador) - antes;
            if (ganho <= 0.000001) continue;

            const double prioridade = ganho *
                relevanciaCircuito(*gp, tipo.componente) *
                100000.0 / tipo.custo;

            sugestoes.push_back({piloto->getId(), piloto->getNome(),
                tipo.componente, tipo.custo, tipo.incremento,
                ganho, prioridade, false});
        }

        const std::array<std::pair<double, double>, 3> manutencoes{{
            {10.0, 100000.0}, {25.0, 250000.0}, {50.0, 500000.0}
        }};
        for (const auto& tipo : manutencoes) {
            if (saldo - tipo.second < reserva) continue;
            Carro hipotetico = atual;
            hipotetico.restaurarCondicao(tipo.first);
            const double ganho = indice(*piloto, hipotetico, *gp, simulador) - antes;
            if (ganho <= 0.000001) continue;

            const double prioridade = ganho * 100000.0 / tipo.second;
            sugestoes.push_back({piloto->getId(), piloto->getNome(),
                "manutencao", tipo.second, tipo.first,
                ganho, prioridade, true});
        }
    }

    std::stable_sort(sugestoes.begin(), sugestoes.end(),
        [](const SugestaoInvestimento& a, const SugestaoInvestimento& b) {
            if (a.prioridade != b.prioridade) return a.prioridade > b.prioridade;
            if (a.custo != b.custo) return a.custo < b.custo;
            if (a.idPiloto != b.idPiloto) return a.idPiloto < b.idPiloto;
            return a.componente < b.componente;
        });
    return sugestoes;
}

std::string InteligenciaEstrategica::gerar(
    const Campeonato& campeonato,
    const SimuladorDesempenho& simulador
) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << "\n===== INTELIGENCIA ESTRATEGICA - MERCEDES =====" << std::endl;

    const EquipeControlavel& mercedes = campeonato.getMercedes();
    const double saldo = mercedes.getFinanceiro().getSaldo();
    const double reserva = reservaMinima(mercedes);
    out << "Saldo: R$ " << saldo
        << " | Reserva recomendada: R$ " << reserva << '\n';
    out << "Orcamento livre para investimentos: R$ "
        << std::max(0.0, saldo - reserva) << '\n';

    const Corrida* atual = proximoGP(campeonato);
    if (atual == nullptr) {
        out << "Nao ha GPs pendentes nesta temporada.\n";
        return out.str();
    }

    out << "\n--- PROXIMOS GPs E PROJECOES ---\n";
    std::size_t exibidos = 0;
    for (std::size_t i = campeonato.getEtapaAtual();
         i < campeonato.quantidadeEtapas() && exibidos < 3; ++i) {
        const Corrida& gp = campeonato.getCorrida(i);
        if (gp.getEstado() != EstadoCorrida::NAO_INICIADA) continue;
        ++exibidos;
        Circuito pista = gp.getCircuito();
        out << "GP " << (i + 1) << " - " << pista.getNome()
            << " | " << gp.getData() << " | " << nomeClima(gp.getClima()) << '\n';

        const auto grid = classificar(campeonato, gp, simulador);
        for (std::size_t p = 0; p < grid.size(); ++p) {
            if (grid[p].equipe == mercedes.getNome()) {
                out << "  " << grid[p].piloto->getNome()
                    << ": ranking teorico P" << (p + 1)
                    << "/" << grid.size() << " (indice "
                    << grid[p].indice << ")\n";
            }
        }
        const auto rival = std::find_if(grid.begin(), grid.end(),
            [&mercedes](const IndicePiloto& p) {
                return p.equipe != mercedes.getNome();
            });
        if (rival != grid.end()) {
            out << "  Rival de maior indice: " << rival->piloto->getNome()
                << " - " << rival->equipe << " (" << rival->indice << ")\n";
        }
        out << "  Pneus sugeridos: " << pneusSugeridos(gp) << '\n';
    }

    out << "\n--- RECOMENDACOES PARA O PROXIMO GP ---\n";
    const auto sugestoes = recomendar(campeonato, simulador);
    if (sugestoes.empty()) {
        out << "Nenhuma melhoria viavel que preserve a reserva financeira.\n";
    }
    const std::size_t limite = std::min<std::size_t>(sugestoes.size(), 8);
    for (std::size_t i = 0; i < limite; ++i) {
        const auto& s = sugestoes[i];
        out << (i + 1) << ". " << s.nomePiloto << " - "
            << s.componente << " +" << s.incremento
            << " | R$ " << s.custo
            << " | Ganho minimo estimado de indice: +" << s.ganhoEstimado
            << " | prioridade: " << s.prioridade << '\n';
    }
    out << "\nAs posicoes sao um ranking heuristico por indice, nao previsoes de chegada.\n"
        << "O ganho usa a formula atual do simulador, sem sorteios, pneus ou falhas.\n"
        << "A relevancia do circuito apenas ordena conselhos; nao muda os pesos do motor.\n"
        << "Escolher o investimento nao compra automaticamente: use a opcao 24." << std::endl;
        
    return out.str();
}

bool InteligenciaEstrategica::aplicar(
    Campeonato& campeonato,
    const SimuladorDesempenho& simulador,
    std::size_t indiceSugestao
) {
    const Corrida* gp = proximoGP(campeonato);
    if (gp == nullptr) return false;
    const auto sugestoes = recomendar(campeonato, simulador);
    if (indiceSugestao >= sugestoes.size()) return false;
    const SugestaoInvestimento& s = sugestoes[indiceSugestao];

    if (s.manutencao) {
        return campeonato.getMercedes().realizarManutencao(
            s.idPiloto, s.incremento, s.custo, gp->getData()
        );
    }
    return campeonato.getMercedes().melhorarCarro(
        s.idPiloto, s.componente, s.incremento, s.custo, gp->getData()
    );
}

void InteligenciaEstrategica::exportar(
    const Campeonato& campeonato,
    const SimuladorDesempenho& simulador,
    const std::string& caminho
) {
    if (caminho.empty()) {
        throw std::invalid_argument("Caminho de relatorio vazio.");
    }
    const std::filesystem::path destino(caminho);
    if (destino.has_parent_path()) {
        std::filesystem::create_directories(destino.parent_path());
    }
    std::ofstream arquivo(destino, std::ios::out | std::ios::trunc);
    if (!arquivo) {
        throw std::runtime_error("Nao foi possivel criar o relatorio estrategico.");
    }
    arquivo << gerar(campeonato, simulador);
    arquivo.flush();
    if (!arquivo) {
        throw std::runtime_error("Falha ao gravar relatorio estrategico.");
    }
}
