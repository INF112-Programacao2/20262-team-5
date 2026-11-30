
#include "RelatorioGerencial.hpp"

#include "Campeonato.hpp"
#include "financeiro.hpp"
#include "funcionario.hpp"
#include "piloto.hpp"
#include "transacao.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

struct ResumoPiloto {
    int corridas = 0;
    int vitorias = 0;
    int podios = 0;
    int abandonos = 0;
    int desclassificacoes = 0;
    int pontosNaPista = 0;
};

struct ResumoGasto {
    double melhoria = 0.0;
    double manutencao = 0.0;
    double folha = 0.0;
    double outros = 0.0;
};

std::string valorMonetario(double valor) {
    std::ostringstream saida;
    saida << std::fixed << std::setprecision(2) << "R$ " << valor;
    return saida.str();
}

void cabecalho(std::ostringstream& saida, const std::string& nome) {
    saida << "\n========== " << nome << " ==========\n";
}

// Nao se pressupoe que registros financeiros tenham uma data de GP.
// Operacoes mensais ou de outras datas permanecem sem etapa atribuida.
ResumoGasto classificarGastos(const Financeiro& financeiro,
                              std::map<std::string, double>& porData,
                              double& semDataDeGP,
                              const std::unordered_set<std::string>& datasGP) {
    ResumoGasto resumo;

    for (std::size_t i = 0; i < financeiro.quantidadeTransacoes(); ++i) {
        // Transacao conserva getters nao-const na implementacao original.
        Transacao transacao = financeiro.getTransacao(static_cast<int>(i));
        const double valor = transacao.getValor();
        if (valor >= 0.0) {
            continue;
        }
        const double despesa = -valor;
        const std::string descricao = transacao.getDescricao();
        const std::string data = transacao.getData();

        if (descricao.find("Melhoria de ") == 0) {
            resumo.melhoria += despesa;
        } else if (descricao.find("Manutencao do carro") == 0) {
            resumo.manutencao += despesa;
        } else if (descricao.find("Folha salarial") == 0) {
            resumo.folha += despesa;
        } else {
            resumo.outros += despesa;
        }

        if (datasGP.count(data) != 0) {
            porData[data] += despesa;
        } else {
            semDataDeGP += despesa;
        }
    }

    return resumo;
}

} // namespace

std::string RelatorioGerencial::gerar(const Campeonato& campeonato) {
    const EquipeControlavel& mercedes = campeonato.getMercedes();
    const Financeiro& financeiro = mercedes.getFinanceiro();
    const ClassificacaoCampeonato classificacao = campeonato.calcularClassificacao();

    std::ostringstream saida;
    saida << std::fixed << std::setprecision(2);
    saida << "RELATORIO GERENCIAL - MERCEDES F1 MANAGER\n"
          << "Temporada: " << campeonato.getTemporada() << '\n';

    std::size_t disputadas = 0;
    std::unordered_set<std::string> datasGP;
    for (std::size_t i = 0; i < campeonato.quantidadeEtapas(); ++i) {
        const Corrida& corrida = campeonato.getCorrida(i);
        datasGP.insert(corrida.getData());
        if (corrida.getEstado() == EstadoCorrida::FINALIZADA) {
            ++disputadas;
        }
    }
    saida << "GPs disputados: " << disputadas << " de "
          << campeonato.quantidadeEtapas() << '\n';
    if (campeonato.temporadaFinalizada()) {
        saida << "Etapa atual: temporada encerrada\n";
    } else {
        saida << "Etapa atual: " << (campeonato.getEtapaAtual() + 1) << '\n';
    }

    cabecalho(saida, "CAMPEONATO E RIVAIS");
    int posicaoMercedes = 0;
    int pontosMercedes = 0;
    int maiorRival = 0;
    std::string nomeRival = "Nenhum";

    for (std::size_t i = 0; i < classificacao.equipes.size(); ++i) {
        const auto& equipe = classificacao.equipes[i];
        saida << (i + 1) << ". " << equipe.equipe << " - "
              << equipe.pontos << " pts, " << equipe.vitorias << " vitorias\n";
        if (equipe.equipe == mercedes.getNome()) {
            posicaoMercedes = static_cast<int>(i + 1);
            pontosMercedes = equipe.pontos;
        } else if (nomeRival == "Nenhum" || equipe.pontos > maiorRival) {
            maiorRival = equipe.pontos;
            nomeRival = equipe.equipe;
        }
    }
    saida << "Mercedes na classificacao: " << posicaoMercedes << "a posicao\n"
          << "Melhor rival: " << nomeRival << " (" << maiorRival << " pts)\n"
          << "Diferenca Mercedes - melhor rival: "
          << (pontosMercedes - maiorRival) << " pts\n";

    cabecalho(saida, "PILOTOS E DESEMPENHO");
    std::unordered_set<const Piloto*> pilotosMercedes;
    std::unordered_map<const Piloto*, ResumoPiloto> resumos;
    for (const Piloto* piloto : mercedes.listarPilotos()) {
        pilotosMercedes.insert(piloto);
        resumos[piloto] = {};
    }

    for (std::size_t i = 0; i < campeonato.quantidadeEtapas(); ++i) {
        const Corrida& corrida = campeonato.getCorrida(i);
        if (corrida.getEstado() != EstadoCorrida::FINALIZADA) {
            continue;
        }
        for (const Resultado& r : corrida.getResultados()) {
            const Piloto* piloto = &r.getPiloto();
            if (pilotosMercedes.count(piloto) == 0) {
                continue;
            }
            ResumoPiloto& resumo = resumos[piloto];
            ++resumo.corridas;
            resumo.pontosNaPista += r.getPontos();
            if (r.getDesclassificado()) {
                ++resumo.desclassificacoes;
            } else if (!r.getCompletouCorrida()) {
                ++resumo.abandonos;
            } else {
                if (r.getColocacao() == 1) ++resumo.vitorias;
                if (r.getColocacao() >= 1 && r.getColocacao() <= 3) {
                    ++resumo.podios;
                }
            }
        }
    }

    for (const Piloto* piloto : mercedes.listarPilotos()) {
        const ResumoPiloto& resumo = resumos.at(piloto);
        saida << piloto->getNome() << " (#" << piloto->getId() << ")\n"
              << "  Campeonato: " << piloto->getPontos() << " pts; "
              << piloto->getVitorias() << " vitorias\n"
              << "  Nesta temporada registrada: " << resumo.corridas << " GPs, "
              << resumo.podios << " podios, " << resumo.abandonos << " DNF, "
              << resumo.desclassificacoes << " DSQ; "
              << resumo.pontosNaPista << " pontos nos resultados\n";
    }

    // Associa pilotos a equipes usando apenas interfaces publicas.
    std::unordered_map<const Piloto*, std::string> equipeDoPiloto;
    for (std::size_t i = 0; i < campeonato.quantidadeEquipes(); ++i) {
        const Equipe& equipe = campeonato.getEquipe(i);
        for (const Piloto* piloto : equipe.listarPilotos()) {
            equipeDoPiloto[piloto] = equipe.getNome();
        }
    }

    cabecalho(saida, "RESULTADOS POR GP");
    if (disputadas == 0) {
        saida << "Nenhum GP foi concluido.\n";
    }
    for (std::size_t i = 0; i < campeonato.quantidadeEtapas(); ++i) {
        const Corrida& corrida = campeonato.getCorrida(i);
        if (corrida.getEstado() != EstadoCorrida::FINALIZADA) continue;

        Circuito circuito = corrida.getCircuito();
        int pontosGP = 0;
        std::map<std::string, int> pontosPorEquipe;
        for (const Resultado& r : corrida.getResultados()) {
            const auto it = equipeDoPiloto.find(&r.getPiloto());
            if (it != equipeDoPiloto.end()) {
                pontosPorEquipe[it->second] += r.getPontos();
            }
        }
        saida << "GP " << (i + 1) << ": " << circuito.getNome()
              << " (" << corrida.getData() << ")\n";
        for (const Resultado& r : corrida.getResultados()) {
            if (pilotosMercedes.count(&r.getPiloto()) == 0) continue;
            pontosGP += r.getPontos();
            const std::string situacao = r.getDesclassificado() ? "DSQ" :
                r.getCompletouCorrida() ? "Finalizou" : "DNF";
            saida << "  " << r.getPiloto().getNome() << ": P"
                  << r.getColocacao() << ", " << r.getPontos()
                  << " pts, " << situacao << '\n';
        }
        saida << "  Pontos Mercedes no GP: " << pontosGP << '\n';
        std::string rivalDaEtapa = "Nenhum";
        int pontosRivalEtapa = 0;
        for (const auto& registro : pontosPorEquipe) {
            if (registro.first == mercedes.getNome()) continue;
            if (rivalDaEtapa == "Nenhum" || registro.second > pontosRivalEtapa) {
                rivalDaEtapa = registro.first;
                pontosRivalEtapa = registro.second;
            }
        }
        if (rivalDaEtapa != "Nenhum") {
            saida << "  Melhor rival no GP: " << rivalDaEtapa << " ("
                  << pontosRivalEtapa << " pts), diferenca: "
                  << (pontosGP - pontosRivalEtapa) << " pts\n";
        }
    }

    cabecalho(saida, "GARAGEM E EVOLUCAO DOS CARROS");
    for (const Piloto* piloto : mercedes.listarPilotos()) {
        const Carro& carro = piloto->getCarro();
        saida << piloto->getNome() << " - " << carro.getModelo() << '\n'
              << "  Desempenho: " << carro.calcularDesempenho()
              << " | Condicao: " << carro.getCondicao() << "%\n"
              << "  Motor: " << carro.qualidadeMotor()
              << " | Freio: " << carro.qualidadeFreio()
              << " | Suspensao: " << carro.qualidadeSuspensao()
              << " | Chassi: " << carro.qualidadeChassi() << '\n';
        if (carro.getCondicao() < 60.0) {
            saida << "  Atencao: manutencao recomendada.\n";
        }
    }
    saida << "Indicadores de qualidade atuais; a variacao historica de cada componente "
          << "exige snapshots que ainda nao sao armazenados.\n";

    cabecalho(saida, "FINANCEIRO");
    saida << "Orcamento inicial: " << valorMonetario(financeiro.getOrcamento()) << '\n'
          << "Saldo atual: " << valorMonetario(financeiro.getSaldo()) << '\n'
          << "Receitas acumuladas: " << valorMonetario(financeiro.getReceitasTotais()) << '\n'
          << "Despesas acumuladas: " << valorMonetario(financeiro.getDespesasTotais()) << '\n'
          << "Transacoes registradas: " << financeiro.quantidadeTransacoes() << '\n';

    std::map<std::string, double> gastosPorData;
    double semDataDeGP = 0.0;
    const ResumoGasto gastos = classificarGastos(
        financeiro, gastosPorData, semDataDeGP, datasGP
    );
    saida << "Gastos com melhorias: " << valorMonetario(gastos.melhoria) << '\n'
          << "Gastos com manutencao: " << valorMonetario(gastos.manutencao) << '\n'
          << "Folha salarial paga: " << valorMonetario(gastos.folha) << '\n'
          << "Outras despesas: " << valorMonetario(gastos.outros) << '\n';

    cabecalho(saida, "GASTOS POR DATA DE GP");
    for (std::size_t i = 0; i < campeonato.quantidadeEtapas(); ++i) {
        const Corrida& corrida = campeonato.getCorrida(i);
        Circuito circuito = corrida.getCircuito();
        saida << "GP " << (i + 1) << " - " << circuito.getNome() << " ("
              << corrida.getData() << "): "
              << valorMonetario(gastosPorData[corrida.getData()]) << '\n';
    }
    saida << "Despesas sem data exata de GP: "
          << valorMonetario(semDataDeGP) << '\n'
          << "Observacao: esta secao relaciona transacoes pela data exata. "
          << "Nao equivale ao custo total de participar de um GP.\n";

    cabecalho(saida, "PESSOAL E CONTRATOS");
    const auto funcionarios = mercedes.listarFuncionarios();
    saida << "Funcionarios: " << funcionarios.size() << '\n';
    for (const Funcionario* f : funcionarios) {
        saida << "  " << f->getNome() << " - " << f->getCargo()
              << " | Salario: " << valorMonetario(f->getContrato().getSalario())
              << " | Contrato: " << f->getContrato().getDuracao()
              << " ano(s)\n";
    }
    for (const Piloto* piloto : mercedes.listarPilotos()) {
        saida << "  Piloto " << piloto->getNome()
              << " | Salario: " << valorMonetario(piloto->getContrato().getSalario())
              << " | Contrato: " << piloto->getContrato().getDuracao()
              << " ano(s)\n";
    }
    const double folha = mercedes.folhaSalarialMensal();
    saida << "Folha mensal: " << valorMonetario(folha) << '\n';
    if (folha > 0.0) {
        saida << "Saldo / folha mensal (sem outros custos e receitas): "
              << financeiro.getSaldo() / folha << " meses\n";
    }
    saida << "Competencias de folha pagas: "
          << mercedes.competenciasPagas().size() << '\n';
    return saida.str();
}

void RelatorioGerencial::exportar(const Campeonato& campeonato,
                                 const std::string& caminho) {
    if (caminho.empty()) {
        throw std::invalid_argument("Caminho de relatorio vazio.");
    }
    const std::filesystem::path destino(caminho);
    if (destino.has_parent_path()) {
        std::filesystem::create_directories(destino.parent_path());
    }
    std::ofstream arquivo(destino, std::ios::out | std::ios::trunc);
    if (!arquivo.is_open()) {
        throw std::runtime_error("Nao foi possivel criar o arquivo de relatorio.");
    }
    arquivo << gerar(campeonato);
    arquivo.flush();
    if (!arquivo) {
        throw std::runtime_error("Falha ao gravar o relatorio gerencial.");
    }
}
