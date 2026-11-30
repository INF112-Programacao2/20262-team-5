
#include "Campeonato.hpp"
#include "funcionario.hpp"
#include "HistoricoF1.hpp"
#include "Persistencia.hpp"
#include "RelatorioGerencial.hpp"
#include "EvolucaoMercedes.hpp"
#include "InteligenciaEstrategica.hpp"
#include "MoralEquipe.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// ==========================================
// LEITURA E VALIDACAO DE ENTRADAS
// ==========================================

std::string lerTexto(const std::string& mensagem) {
    while (true) {
        std::cout << mensagem;

        std::string texto;

        if (!std::getline(std::cin, texto)) {
            throw std::runtime_error("Entrada encerrada.");
        }

        if (texto.find_first_not_of(" \t\r\n") !=
            std::string::npos) {
            return texto;
        }

        std::cout << "O campo nao pode ficar vazio.\n";
    }
}

int lerInteiro(
    const std::string& mensagem,
    int minimo,
    int maximo
) {
    while (true) {
        const std::string entrada = lerTexto(mensagem);
        std::istringstream fluxo(entrada);

        int valor = 0;
        char extra = '\0';

        if ((fluxo >> valor) &&
            !(fluxo >> extra) &&
            valor >= minimo &&
            valor <= maximo) {
            return valor;
        }

        std::cout
            << "Digite um inteiro entre "
            << minimo << " e " << maximo << ".\n";
    }
}

double lerValor(
    const std::string& mensagem,
    double minimo,
    double maximo
) {
    while (true) {
        const std::string entrada = lerTexto(mensagem);
        std::istringstream fluxo(entrada);

        double valor = 0.0;
        char extra = '\0';

        if ((fluxo >> valor) &&
            !(fluxo >> extra) &&
            std::isfinite(valor) &&
            valor >= minimo &&
            valor <= maximo) {
            return valor;
        }

        std::cout
            << "Valor invalido. Intervalo permitido: "
            << minimo << " a " << maximo << ".\n";
    }
}

// ==========================================
// DADOS DO CAMPEONATO
// ==========================================

const char* nomeClima(int clima) {
    switch (clima) {
        case 1:
            return "Sol";
        case 2:
            return "Nublado";
        case 3:
            return "Chuva";
        default:
            return "Desconhecido";
    }
}

std::string dataReferencia(
    const Campeonato& campeonato
) {
    const Corrida* atual =
        campeonato.getCorridaAtual();

    if (atual != nullptr) {
        return atual->getData();
    }

    return campeonato.getCorrida(
        campeonato.quantidadeEtapas() - 1
    ).getData();
}

// ==========================================
// CALENDARIO
// ==========================================

void exibirCalendario(
    const Campeonato& campeonato
) {
    std::cout
        << "\n========== CALENDARIO ==========\n";

    for (
        std::size_t i = 0;
        i < campeonato.quantidadeEtapas();
        ++i
    ) {
        const Corrida& gp =
            campeonato.getCorrida(i);

        Circuito pista = gp.getCircuito();

        const char* estado =
            gp.getEstado() == EstadoCorrida::FINALIZADA
                ? "CONCLUIDO"
                : (i == campeonato.getEtapaAtual()
                    ? "ATUAL"
                    : "PENDENTE");

        std::cout
            << std::setw(2) << (i + 1) << ". "
            << std::left
            << std::setw(23) << pista.getNome()
            << std::right
            << " | " << gp.getData()
            << " | " << nomeClima(gp.getClima())
            << " | " << estado << '\n';
    }
}

void exibirProximaEtapa(
    const Campeonato& campeonato
) {
    const Corrida* gp =
        campeonato.getCorridaAtual();

    if (!gp) {
        std::cout << "Temporada encerrada.\n";
        return;
    }

    Circuito pista = gp->getCircuito();

    std::cout
        << "Etapa "
        << (campeonato.getEtapaAtual() + 1)
        << "/" << campeonato.quantidadeEtapas()
        << ": " << pista.getNome()
        << " (" << pista.getPais() << ")\n"
        << "Data: " << gp->getData()
        << " | Clima: " << nomeClima(gp->getClima())
        << " | Voltas: " << gp->getQtdVoltas()
        << '\n';

    if (gp->getEstado() ==
        EstadoCorrida::FINALIZADA) {
        std::cout
            << "GP concluido. Use a opcao de avancar etapa.\n";
    }
}

// ==========================================
// RESULTADOS DE CORRIDA
// ==========================================

void exibirResultado(const Corrida& gp) {
    if (gp.getEstado() != EstadoCorrida::FINALIZADA) {
        std::cout
            << "Este GP ainda nao foi disputado.\n";
        return;
    }

    std::cout
        << "\n===== RESULTADO: "
        << gp.getCircuito().getNome()
        << " =====\n";

    for (const Resultado& r : gp.getResultados()) {
        const std::string situacao =
            r.getDesclassificado() ? "DSQ" :
            (r.getCompletouCorrida() ? "OK" : "DNF");

        std::cout
            << std::setw(2) << r.getColocacao()
            << "  "
            << std::left << std::setw(23)
            << r.getPiloto().getNome()
            << std::right
            << " #" << std::setw(2)
            << r.getPiloto().getId()
            << " | " << std::setw(3)
            << r.getPontos() << " pts"
            << " | " << std::setw(2)
            << r.getVoltasConcluidas() << " voltas"
            << " | " << situacao
            << " | " << r.getOcorrencia() << '\n';
    }
}

void exibirUltimoResultado(
    const Campeonato& campeonato
) {
    if (campeonato.quantidadeEtapas() == 0) {
        return;
    }

    std::size_t indice =
        campeonato.getEtapaAtual();

    if (indice == campeonato.quantidadeEtapas()) {
        --indice;
    }
    else if (
        campeonato.getCorrida(indice).getEstado() !=
        EstadoCorrida::FINALIZADA
    ) {
        if (indice == 0) {
            std::cout
                << "Nenhuma corrida disputada ate agora.\n";
            return;
        }

        --indice;
    }

    exibirResultado(
        campeonato.getCorrida(indice)
    );
}

// ==========================================
// CLASSIFICACAO
// ==========================================

void exibirClassificacao(
    const Campeonato& campeonato,
    bool construtores
) {
    const ClassificacaoCampeonato tabela =
        campeonato.calcularClassificacao();

    if (construtores) {
        std::cout
            << "\n===== CONSTRUTORES =====\n";

        int posicao = 1;

        for (const PosicaoEquipe& item :
             tabela.equipes) {
            std::cout
                << std::setw(2) << posicao++ << ". "
                << std::left << std::setw(18)
                << item.equipe << std::right
                << " | " << std::setw(4)
                << item.pontos << " pts"
                << " | " << item.vitorias
                << " vitorias\n";
        }
    }
    else {
        std::cout
            << "\n===== PILOTOS =====\n";

        int posicao = 1;

        for (const PosicaoPiloto& item :
             tabela.pilotos) {
            std::cout
                << std::setw(2) << posicao++ << ". "
                << std::left << std::setw(23)
                << item.piloto
                << std::setw(16) << item.equipe
                << std::right
                << " | " << std::setw(4)
                << item.pontos << " pts"
                << " | " << item.vitorias
                << " vitorias\n";
        }
    }
}

// ==========================================
// GARAGEM MERCEDES
// ==========================================

void exibirCarros(
    EquipeControlavel& mercedes
) {
    std::cout
        << "\n===== GARAGEM MERCEDES =====\n";

    for (
        const Piloto* piloto :
        mercedes.listarPilotos()
    ) {
        const Carro& carro =
            piloto->getCarro();

        std::cout
            << piloto->getNome()
            << " (#" << piloto->getId() << ")\n"
            << "  Modelo: " << carro.getModelo()
            << " | Desempenho: "
            << std::fixed << std::setprecision(2)
            << carro.calcularDesempenho()
            << " | Condicao: "
            << carro.getCondicao()
            << "%\n";
    }
}

Piloto& escolherPiloto(
    EquipeControlavel& mercedes
) {
    const auto pilotos =
        mercedes.listarPilotos();

    if (pilotos.empty()) {
        throw std::logic_error(
            "Mercedes sem pilotos."
        );
    }

    for (
        std::size_t i = 0;
        i < pilotos.size();
        ++i
    ) {
        std::cout
            << (i + 1) << ". "
            << pilotos[i]->getNome() << '\n';
    }

    const int opcao = lerInteiro(
        "Selecione o piloto: ",
        1,
        static_cast<int>(pilotos.size())
    );

    return *pilotos[
        static_cast<std::size_t>(opcao - 1)
    ];
}

// ==========================================
// MELHORIAS DE COMPONENTES
// ==========================================

void melhorarCarro(
    Campeonato& campeonato,
    MoralEquipe& moral
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    Piloto& piloto =
        escolherPiloto(mercedes);

    const std::string componentes[] = {
        "motor",
        "freio",
        "suspensao",
        "chassi"
    };

    const double custos[] = {
        500000.0,
        250000.0,
        300000.0,
        400000.0
    };

    while (true) {
        std::cout
            << "\n1. Motor      (+2 pontos, custo 500000)\n"
            << "2. Freio      (+2 pontos, custo 250000)\n"
            << "3. Suspensao  (+2 pontos, custo 300000)\n"
            << "4. Chassi     (+2 pontos, custo 400000)\n"
            << "0. Voltar\n";

        const int opcao = lerInteiro(
            "Componente: ", 0, 4
        );

        if (opcao == 0) {
            break;
        }

        const std::size_t indice =
            static_cast<std::size_t>(opcao - 1);

        const bool realizada =
            mercedes.melhorarCarro(
                piloto.getId(),
                componentes[indice],
                2.0,
                custos[indice],
                dataReferencia(campeonato)
            );

        if (realizada) {
            moral.registrarMelhoria(piloto.getId());
        }

        std::cout
            << (realizada
                ? "Melhoria concluida!\n"
                : "Compra recusada: saldo insuficiente ou peca no limite.\n");

        exibirCarros(mercedes);
    }
}

// ==========================================
// MANUTENCAO DOS CARROS
// ==========================================

void realizarManutencao(
    Campeonato& campeonato,
    MoralEquipe& moral
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    Piloto& piloto =
        escolherPiloto(mercedes);

    std::cout
        << "Condicao atual: "
        << piloto.getCarro().getCondicao()
        << "%\n"
        << "1. Revisao leve  (+10 pontos, custo 100000)\n"
        << "2. Revisao media (+25 pontos, custo 250000)\n"
        << "3. Revisao total (+50 pontos, custo 500000)\n";

    const int opcao = lerInteiro(
        "Manutencao: ", 1, 3
    );

    const double pontos[] = {
        10.0,
        25.0,
        50.0
    };

    const double custos[] = {
        100000.0,
        250000.0,
        500000.0
    };

    const std::size_t indice =
        static_cast<std::size_t>(opcao - 1);

    const bool realizada =
        mercedes.realizarManutencao(
            piloto.getId(),
            pontos[indice],
            custos[indice],
            dataReferencia(campeonato)
        );

    if (realizada) {
        moral.registrarMelhoria(piloto.getId());
    }

    std::cout
        << (realizada
            ? "Manutencao concluida!\n"
            : "Manutencao recusada: saldo insuficiente ou carro conservado.\n");

    exibirCarros(mercedes);
}

// ==========================================
// CONTRATACAO DE FUNCIONARIOS
// ==========================================

void contratarFuncionario(
    Campeonato& campeonato,
    MoralEquipe& moral,
    std::vector<std::string>& contratados,
    int& proximoId
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    while (true) {
        std::cout
            << "\n1. Engenheiro\n"
            << "2. Mecanico\n"
            << "3. Estrategista\n"
            << "4. Chefe de equipe\n"
            << "0. Voltar\n";

        const int cargo = lerInteiro(
            "Cargo: ", 0, 4
        );

        if (cargo == 0) {
            break;
        }

        const std::string nome =
            lerTexto("Nome: ");

        const int idade = lerInteiro(
            "Idade (18 a 100): ", 18, 100
        );

        const double salario = lerValor(
            "Salario mensal (1000 a 1000000): ",
            1000.0,
            1000000.0
        );

        // Todo funcionario contratado comeca sem tempo de servico.
        const int tempo = 0;

        const Contrato contrato(
            12, salario, 0.0
        );

        const std::string id =
            "F" + std::to_string(proximoId);

        std::unique_ptr<Funcionario> funcionario;

        if (cargo == 1) {
            const std::string especialidade =
                lerTexto("Especialidade: ");

            funcionario =
                std::make_unique<Engenheiro>(
                    nome,
                    id,
                    idade,
                    contrato,
                    tempo,
                    especialidade
                );
        }
        else if (cargo == 2) {
            const int habilidade = lerInteiro(
                "Habilidade (0 a 100): ",
                0, 100
            );

            funcionario =
                std::make_unique<Mecanico>(
                    nome,
                    id,
                    idade,
                    contrato,
                    tempo,
                    habilidade
                );
        }
        else if (cargo == 3) {
            const int experiencia = lerInteiro(
                "Experiencia (0 a 50): ",
                0, 50
            );

            funcionario =
                std::make_unique<Estrategista>(
                    nome,
                    id,
                    idade,
                    contrato,
                    tempo,
                    experiencia
                );
        }
        else {
            const int experiencia = lerInteiro(
                "Experiencia (0 a 50): ",
                0, 50
            );

            funcionario =
                std::make_unique<ChefeEquipe>(
                    nome,
                    id,
                    idade,
                    contrato,
                    tempo,
                    experiencia
                );
        }

        // A propriedade do funcionario passa para a Mercedes.
        mercedes.cadastrarFuncionario(
            std::move(funcionario)
        );

        contratados.push_back(id);
        ++proximoId;

        moral.registrarContratacao(campeonato);

        std::cout
            << "Funcionario contratado! ID: "
            << id
            << ". O salario entrara na folha mensal.\n";
    }
}

// ==========================================
// CONSULTA DE FUNCIONARIOS
// ==========================================

void exibirFuncionarios(
    const EquipeControlavel& mercedes,
    const std::vector<std::string>& contratados
) {
    std::cout
        << "\n===== FUNCIONARIOS MERCEDES =====\n";

    if (contratados.empty()) {
        std::cout
            << "Nenhum funcionario contratado.\n";
    }

    for (const std::string& id : contratados) {
        const Funcionario* funcionario =
            mercedes.buscarFuncionario(id);

        if (funcionario != nullptr) {
            std::cout
                << funcionario->getNome()
                << " (" << funcionario->getCargo()
                << ") | ID " << id
                << " | salario "
                << funcionario->getContrato().getSalario()
                << " | impacto "
                << funcionario->calcularImpacto()
                << '\n';
        }
    }

    std::cout
        << "Total de funcionarios: "
        << mercedes.quantidadeFuncionarios()
        << '\n'
        << "Folha salarial total (pilotos + funcionarios): "
        << mercedes.folhaSalarialMensal()
        << '\n'
        << "Bonus estrategico: "
        << mercedes.calcularBonusEstrategia()
        << '\n';
}

// ==========================================
// PAGAMENTO DE SALARIOS
// ==========================================

void pagarSalarios(
    Campeonato& campeonato,
    MoralEquipe& moral
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    const std::string competencia =
        dataReferencia(campeonato).substr(0, 7);

    std::cout
        << "Competencia: " << competencia
        << " | Folha: "
        << mercedes.folhaSalarialMensal()
        << '\n';

    if (mercedes.folhaJaPaga(competencia)) {
        std::cout
            << "Esta competencia ja foi paga.\n";
        return;
    }

    if (mercedes.pagarFolhaMensal(competencia)) {
        moral.registrarPagamentoSalarios();

        std::cout
            << "Folha paga! Novo saldo: "
            << mercedes.getFinanceiro().getSaldo()
            << '\n';
    }
    else {
        std::cout
            << "Pagamento nao realizado: saldo insuficiente ou folha vazia.\n";
    }
}

// ==========================================
// FINANCEIRO
// ==========================================

void exibirFinanceiro(
    const EquipeControlavel& mercedes
) {
    const Financeiro& financeiro =
        mercedes.getFinanceiro();

    std::cout
        << "\n===== FINANCEIRO MERCEDES =====\n"
        << "Orcamento inicial: "
        << financeiro.getOrcamento() << '\n'
        << "Saldo atual: "
        << financeiro.getSaldo() << '\n'
        << "Receitas: "
        << financeiro.getReceitasTotais() << '\n'
        << "Despesas: "
        << financeiro.getDespesasTotais() << '\n';

    if (financeiro.quantidadeTransacoes() == 0) {
        std::cout
            << "Sem transacoes registradas.\n";
    }
    else {
        mercedes.gerenciarFinanceiro();
    }
}

// ==========================================
// HISTORICO REAL DE CORRIDAS
// ==========================================

void exibirHistoricoF1() {
    BancoHistoricoF1 historico;

    try {
        historico.carregar();
    }
    catch (const std::exception& erro) {
        std::cout
            << "Historico indisponivel: " << erro.what() << '\n'
            << "Execute make importar-historico para preparar os dados.\n";
        return;
    }

    std::cout
        << "\n===== HISTORICO F1: 2022-2025 =====\n"
        << "GPs registrados: "
        << historico.quantidadeGps() << '\n'
        << "Resultados individuais: "
        << historico.quantidadeResultados() << '\n';

    const ResumoHistorico mercedes =
        historico.resumirEquipe("mercedes");

    std::cout
        << "Pontos da Mercedes em GPs: "
        << mercedes.pontos << '\n';

    std::cout
        << "Alguns IDs: 63 Russell, 12 Antonelli, "
        << "3 Verstappen, 1 Norris, 81 Piastri.\n";

    const std::string id =
        lerTexto("ID do piloto: ");

    const ResumoHistorico resumo =
        historico.resumirPiloto(id);

    if (resumo.gps == 0) {
        std::cout
            << "Nenhum resultado encontrado para esse piloto.\n";
        return;
    }

    std::cout
        << "\nCorridas registradas: "
        << resumo.gps << '\n'
        << "Largadas: " << resumo.largadas << '\n'
        << "Classificacoes: " << resumo.classificados << '\n'
        << "Abandonos: " << resumo.abandonos << '\n'
        << "Vitorias: " << resumo.vitorias << '\n'
        << "Podios: " << resumo.podios << '\n'
        << "Pontos em GPs: " << resumo.pontos << '\n'
        << "Media de grid: " << std::fixed
        << std::setprecision(2)
        << resumo.mediaGrid << '\n'
        << "Media de chegada: "
        << resumo.mediaChegada << '\n'
        << "Taxa de classificacao: "
        << resumo.taxaClassificacao * 100.0 << "%\n";
}

// ==========================================
// ESTRATEGIA DE PNEUS DA MERCEDES
// ==========================================

void planejarPneusMercedes(
    Campeonato& campeonato,
    SimuladorDesempenho& simulador
) {
    const Corrida* corrida =
        campeonato.getCorridaAtual();

    if (corrida == nullptr ||
        corrida->getEstado() != EstadoCorrida::NAO_INICIADA) {
        std::cout
            << "Nao ha GP pendente para planejar.\n";
        return;
    }

    Piloto& piloto =
        escolherPiloto(campeonato.getMercedes());

    std::cout
        << "\n===== PLANO DE PNEUS: "
        << piloto.getNome() << " =====\n"
        << "Clima previsto: "
        << nomeClima(corrida->getClima()) << '\n'
        << "1. Macio\n"
        << "2. Medio\n"
        << "3. Duro\n"
        << "4. Intermediario\n"
        << "5. Chuva\n";

    const auto inicial =
        static_cast<CompostoPneu>(
            lerInteiro(
                "Pneu de largada: ", 1, 5
            )
        );

    const auto depois =
        static_cast<CompostoPneu>(
            lerInteiro(
                "Pneu apos a parada: ", 1, 5
            )
        );

    const bool seco =
        corrida->getClima() != 3;

    const int voltas =
        corrida->getQtdVoltas();

    if (seco && voltas >= 2 &&
        (static_cast<int>(inicial) > 3 ||
         static_cast<int>(depois) > 3 ||
         inicial == depois)) {
        std::cout
            << "Em pista seca, escolha dois compostos "
            << "secos diferentes.\n";
        return;
    }

    const int minimo =
        seco && voltas >= 2 ? 1 : 0;

    const int maximo =
        voltas >= 2 ? voltas - 1 : 0;

    std::cout
        << "A parada ocorre depois da volta escolhida.\n";

    if (minimo == 0) {
        std::cout
            << "Use zero para nao programar uma parada.\n";
    }

    const int voltaParada = lerInteiro(
        "Volta da parada: ",
        minimo,
        maximo
    );

    const EstrategiaPneus plano{
        inicial,
        depois,
        voltaParada
    };

    simulador.definirEstrategia(
        piloto.getId(),
        plano
    );

    std::cout
        << "Plano registrado para "
        << piloto.getNome() << ": "
        << nomeCompostoPneu(inicial);

    if (voltaParada > 0) {
        std::cout
            << " -> "
            << nomeCompostoPneu(depois)
            << " depois da volta "
            << voltaParada;
    }
    else {
        std::cout
            << " sem parada programada";
    }

    std::cout
        << ".\n"
        << "O plano vale apenas para o proximo GP.\n";
}

// ==========================================
// APOIO AO CARREGAMENTO
// ==========================================

void restaurarIdsFuncionarios(
    const Campeonato& campeonato,
    std::vector<std::string>& contratados,
    int& proximoId
) {
    contratados =
        Persistencia::idsFuncionariosMercedes(campeonato);

    proximoId = 1;

    for (const std::string& id : contratados) {
        if (id.size() <= 1 || id[0] != 'F') {
            continue;
        }

        int numero = 0;
        bool valido = true;

        for (std::size_t i = 1; i < id.size(); ++i) {
            const char c = id[i];

            if (c < '0' || c > '9' ||
                numero > 1000000) {
                valido = false;
                break;
            }

            numero = numero * 10 + (c - '0');
        }

        if (valido && numero >= proximoId) {
            proximoId = numero + 1;
        }
    }
}

// ==========================================
// ESTRUTURA DOS MENUS
// ==========================================

// Cada opcao guarda o nome exibido e o comando
// correspondente no switch principal.
struct OpcaoMenu {
    const char* nome;
    int comando;
};

// Representa uma categoria do menu principal.
struct GrupoMenu {
    const char* nome;
    const OpcaoMenu* opcoes;
    std::size_t quantidade;
};

// ==========================================
// CATEGORIA 1 - CAMPEONATO
// ==========================================

constexpr OpcaoMenu OPCOES_CAMPEONATO[] = {
    {"Calendario completo", 1},
    {"Simular GP atual", 2},
    {"Avancar para a proxima etapa", 3},
    {"Resultado do ultimo GP", 4},
    {"Classificacao de pilotos", 5},
    {"Classificacao de construtores", 6}
};

// ==========================================
// CATEGORIA 2 - GARAGEM
// ==========================================

constexpr OpcaoMenu OPCOES_GARAGEM[] = {
    {"Consultar carros da Mercedes", 7},
    {"Melhorar componentes", 8},
    {"Realizar manutencao", 9},
    {"Consultar evolucao dos carros", 20}
};

// ==========================================
// CATEGORIA 3 - PESSOAS E MORAL
// ==========================================

constexpr OpcaoMenu OPCOES_PESSOAS[] = {
    {"Contratar funcionario", 10},
    {"Consultar funcionarios e salarios", 11},
    {"Pagar folha salarial", 12},
    {"Consultar moral da equipe", 25},
    {"Realizar reuniao de motivacao", 26}
};

// ==========================================
// CATEGORIA 4 - FINANCEIRO
// ==========================================

constexpr OpcaoMenu OPCOES_FINANCEIRO[] = {
    {"Consultar financeiro e transacoes", 13}
};

// ==========================================
// CATEGORIA 5 - ESTRATEGIAS
// ==========================================

constexpr OpcaoMenu OPCOES_ESTRATEGIA[] = {
    {"Planejar pneus e pit stop", 15},
    {"Consultar inteligencia estrategica", 22},
    {"Aplicar investimento recomendado", 24}
};

// ==========================================
// CATEGORIA 6 - RELATORIOS
// ==========================================

constexpr OpcaoMenu OPCOES_RELATORIOS[] = {
    {"Relatorio gerencial da temporada", 18},
    {"Exportar relatorio gerencial", 19},
    {"Exportar evolucao da Mercedes", 21},
    {"Exportar plano estrategico", 23},
    {"Consultar historico F1 (2022-2025)", 14}
};

// ==========================================
// CATEGORIA 7 - PERSISTENCIA
// ==========================================

constexpr OpcaoMenu OPCOES_PERSISTENCIA[] = {
    {"Salvar dados do gerenciamento", 16},
    {"Carregar dados do gerenciamento", 17}
};

// ==========================================
// REGISTRO DAS CATEGORIAS
// ==========================================

constexpr GrupoMenu GRUPOS[] = {
    {
        "CAMPEONATO E CALENDARIO",
        OPCOES_CAMPEONATO,
        6
    },
    {
        "GARAGEM E DESENVOLVIMENTO",
        OPCOES_GARAGEM,
        4
    },
    {
        "PILOTOS, FUNCIONARIOS E MORAL",
        OPCOES_PESSOAS,
        5
    },
    {
        "FINANCEIRO E ORCAMENTO",
        OPCOES_FINANCEIRO,
        1
    },
    {
        "ESTRATEGIA E SIMULACAO",
        OPCOES_ESTRATEGIA,
        3
    },
    {
        "RELATORIOS E ESTATISTICAS",
        OPCOES_RELATORIOS,
        5
    },
    {
        "SALVAR E CARREGAR",
        OPCOES_PERSISTENCIA,
        2
    }
};

// ==========================================
// PAINEL PRINCIPAL
// ==========================================

void exibirPainelPrincipal(
    const Campeonato& campeonato
) {
    std::cout
        << "\n+====================================================+\n"
        << "|          MERCEDES-AMG PETRONAS F1 MANAGER          |\n"
        << "|                 TEMPORADA "
        << campeonato.getTemporada()
        << "                 |\n"
        << "+====================================================+\n";

    const Corrida* gp =
        campeonato.getCorridaAtual();

    if (gp != nullptr) {
        std::cout
            << "| PROXIMO GP: "
            << gp->getCircuito().getNome()
            << " (etapa "
            << (campeonato.getEtapaAtual() + 1)
            << '/'
            << campeonato.quantidadeEtapas()
            << ")\n";
    }
    else {
        std::cout
            << "| TEMPORADA FINALIZADA\n";
    }

    std::cout
        << "| SALDO: R$ "
        << std::fixed
        << std::setprecision(2)
        << campeonato.getMercedes()
               .getFinanceiro()
               .getSaldo()
        << "\n"
        << "+----------------------------------------------------+\n";

    exibirProximaEtapa(campeonato);

    std::cout
        << "+----------------------------------------------------+\n"
        << "|                   MENU PRINCIPAL                   |\n"
        << "+----------------------------------------------------+\n";

    for (std::size_t i = 0; i < 7; ++i) {
        std::cout
            << "| [" << (i + 1) << "] "
            << GRUPOS[i].nome
            << '\n';
    }

    std::cout
        << "| [0] Sair\n"
        << "+====================================================+\n";
}

// ==========================================
// SUBMENUS
// ==========================================

// Retorna o ID do comando escolhido.
// Retorna -1 quando o usuario deseja voltar.
int abrirSubmenu(
    const GrupoMenu& grupo
) {
    while (true) {
        std::cout
            << "\n+====================================================+\n"
            << "| " << grupo.nome << '\n'
            << "+----------------------------------------------------+\n";

        for (
            std::size_t i = 0;
            i < grupo.quantidade;
            ++i
        ) {
            std::cout
                << "| [" << (i + 1) << "] "
                << grupo.opcoes[i].nome
                << '\n';
        }

        std::cout
            << "| [0] Voltar ao menu principal\n"
            << "+====================================================+\n";

        const int escolha = lerInteiro(
            "Escolha: ",
            0,
            static_cast<int>(grupo.quantidade)
        );

        if (escolha == 0) {
            return -1;
        }

        return grupo.opcoes[
            static_cast<std::size_t>(escolha - 1)
        ].comando;
    }
}

// ==========================================
// SELECAO DE COMANDOS
// ==========================================

// Apresenta categorias e submenus.
// O switch principal recebe os mesmos IDs
// utilizados antes da reorganizacao.
int selecionarComando(
    const Campeonato& campeonato
) {
    while (true) {
        exibirPainelPrincipal(campeonato);

        const int categoria = lerInteiro(
            "Selecione uma categoria: ",
            0,
            7
        );

        if (categoria == 0) {
            return 0;
        }

        const int comando = abrirSubmenu(
            GRUPOS[
                static_cast<std::size_t>(categoria - 1)
            ]
        );

        if (comando >= 0) {
            return comando;
        }
    }
}

} // namespace

// ==========================================
// EXECUCAO PRINCIPAL
// ==========================================

int main() {
    try {
        Campeonato campeonato(2026);

        campeonato.carregarDadosPredefinidos();

        SimuladorDesempenho simulador;
        EvolucaoMercedes evolucao;
        MoralEquipe moral(campeonato);

        // A base historica e opcional.
        try {
            BancoHistoricoF1 historico;

            historico.carregar();
            simulador.configurarHistorico(historico);

            std::cout
                << "Calibracao historica de 2022-2025 ativada.\n";
        }
        catch (const std::exception& erro) {
            std::cout
                << "Historico nao aplicado: "
                << erro.what() << '\n'
                << "O campeonato usara os atributos originais.\n";
        }

        // IDs dos funcionarios contratados pelo menu.
        std::vector<std::string> contratados;

        int proximoIdFuncionario = 1;

        std::cout
            << "Bem-vindo ao F1 Manager!\n"
            << "Mercedes e a unica equipe controlavel.\n"
            << "Os atributos e os resultados do campeonato sao ficticios.\n";

        while (true) {
            // A navegacao retorna o comando original.
            const int opcao =
                selecionarComando(campeonato);

            if (opcao == 0) {
                break;
            }

            try {
                switch (opcao) {

                    // ==================================
                    // CAMPEONATO
                    // ==================================

                    case 1:
                        exibirCalendario(campeonato);
                        break;

                    case 2: {
                        const Corrida* atual =
                            campeonato.getCorridaAtual();

                        if (atual == nullptr) {
                            std::cout
                                << "A temporada ja terminou.\n";
                        }
                        else if (
                            atual->getEstado() ==
                            EstadoCorrida::FINALIZADA
                        ) {
                            std::cout
                                << "GP ja disputado. "
                                << "Avance para a proxima etapa.\n";
                        }
                        else {
                            moral.sincronizar(campeonato);

                            campeonato.simularEtapa(
                                simulador,
                                &moral
                            );

                            moral.registrarResultado(
                                campeonato,
                                campeonato.getCorrida(
                                    campeonato.getEtapaAtual()
                                )
                            );

                            if (
                                evolucao.registrar(campeonato)
                            ) {
                                std::cout
                                    << "Evolucao dos carros registrada.\n";
                            }

                            exibirResultado(
                                campeonato.getCorrida(
                                    campeonato.getEtapaAtual()
                                )
                            );
                        }

                        break;
                    }

                    case 3:
                        campeonato.avancarEtapa();

                        if (
                            campeonato.temporadaFinalizada()
                        ) {
                            std::cout
                                << "\nTEMPORADA ENCERRADA!\n";

                            exibirClassificacao(
                                campeonato,
                                false
                            );

                            exibirClassificacao(
                                campeonato,
                                true
                            );
                        }
                        else {
                            std::cout
                                << "Etapa avancada com sucesso.\n";
                        }

                        break;

                    case 4:
                        exibirUltimoResultado(campeonato);
                        break;

                    case 5:
                        exibirClassificacao(
                            campeonato,
                            false
                        );
                        break;

                    case 6:
                        exibirClassificacao(
                            campeonato,
                            true
                        );
                        break;

                    // ==================================
                    // GARAGEM
                    // ==================================

                    case 7:
                        exibirCarros(
                            campeonato.getMercedes()
                        );
                        break;

                    case 8:
                        melhorarCarro(
                            campeonato,
                            moral
                        );
                        break;

                    case 9:
                        realizarManutencao(
                            campeonato,
                            moral
                        );
                        break;

                    // ==================================
                    // FUNCIONARIOS
                    // ==================================

                    case 10:
                        contratarFuncionario(
                            campeonato,
                            moral,
                            contratados,
                            proximoIdFuncionario
                        );
                        break;

                    case 11:
                        exibirFuncionarios(
                            campeonato.getMercedes(),
                            contratados
                        );
                        break;

                    case 12:
                        pagarSalarios(
                            campeonato,
                            moral
                        );
                        break;

                    // ==================================
                    // FINANCEIRO
                    // ==================================

                    case 13:
                        exibirFinanceiro(
                            campeonato.getMercedes()
                        );
                        break;

                    // ==================================
                    // HISTORICO
                    // ==================================

                    case 14:
                        exibirHistoricoF1();
                        break;

                    // ==================================
                    // ESTRATEGIAS
                    // ==================================

                    case 15:
                        planejarPneusMercedes(
                            campeonato,
                            simulador
                        );
                        break;

                    // ==================================
                    // SALVAR
                    // ==================================

                    case 16:
                        Persistencia::salvar(
                            campeonato,
                            simulador
                        );

                        evolucao.salvar(campeonato);
                        moral.salvar(campeonato);

                        std::cout
                            << "Gerenciamento, evolucao e moral salvos.\n";
                        break;

                    // ==================================
                    // CARREGAR
                    // ==================================

                    case 17: {
                        const std::string confirmacao =
                            lerTexto(
                                "Carregar substitui os dados atuais. "
                                "Confirmar (S/N)? "
                            );

                        if (
                            confirmacao != "S" &&
                            confirmacao != "s"
                        ) {
                            std::cout
                                << "Operacao cancelada.\n";
                            break;
                        }

                        Persistencia::carregar(
                            campeonato,
                            simulador
                        );

                        try {
                            if (
                                !evolucao.carregar(campeonato)
                            ) {
                                std::cout
                                    << "Save sem historico de evolucao.\n";
                            }
                        }
                        catch (
                            const std::exception& erro
                        ) {
                            evolucao =
                                EvolucaoMercedes{};

                            std::cout
                                << "Evolucao ignorada: "
                                << erro.what() << '\n';
                        }

                        try {
                            if (
                                !moral.carregar(campeonato)
                            ) {
                                std::cout
                                    << "Save antigo: moral inicializada.\n";
                            }
                        }
                        catch (
                            const std::exception& erro
                        ) {
                            moral =
                                MoralEquipe(campeonato);

                            std::cout
                                << "Moral reiniciada: "
                                << erro.what() << '\n';
                        }

                        restaurarIdsFuncionarios(
                            campeonato,
                            contratados,
                            proximoIdFuncionario
                        );

                        std::cout
                            << "Dados recuperados com sucesso.\n";
                        break;
                    }

                    // ==================================
                    // RELATORIO GERENCIAL
                    // ==================================

                    case 18:
                        std::cout
                            << '\n'
                            << RelatorioGerencial::gerar(
                                campeonato
                            );
                        break;

                    // ==================================
                    // EXPORTAR RELATORIO
                    // ==================================

                    case 19: {
                        const std::string caminho =
                            "data/relatorios/temporada_" +
                            std::to_string(
                                campeonato.getTemporada()
                            ) +
                            ".txt";

                        RelatorioGerencial::exportar(
                            campeonato,
                            caminho
                        );

                        std::cout
                            << "Relatorio exportado para: "
                            << caminho << '\n';
                        break;
                    }

                    // ==================================
                    // EVOLUCAO DOS CARROS
                    // ==================================

                    case 20:
                        std::cout
                            << evolucao.relatorio();
                        break;

                    // ==================================
                    // EXPORTAR EVOLUCAO
                    // ==================================

                    case 21: {
                        const std::string caminho =
                            "data/relatorios/evolucao_" +
                            std::to_string(
                                campeonato.getTemporada()
                            ) +
                            ".txt";

                        std::filesystem::create_directories(
                            "data/relatorios"
                        );

                        std::ofstream arquivo(caminho);

                        if (
                            !arquivo ||
                            !(arquivo << evolucao.relatorio())
                        ) {
                            throw std::runtime_error(
                                "Falha ao exportar evolucao."
                            );
                        }

                        std::cout
                            << "Evolucao exportada: "
                            << caminho << '\n';
                        break;
                    }

                    // ==================================
                    // INTELIGENCIA ESTRATEGICA
                    // ==================================

                    case 22:
                        std::cout
                            << InteligenciaEstrategica::gerar(
                                campeonato,
                                simulador
                            );
                        break;

                    // ==================================
                    // EXPORTAR PLANO ESTRATEGICO
                    // ==================================

                    case 23: {
                        const std::string caminho =
                            "data/relatorios/estrategia_" +
                            std::to_string(
                                campeonato.getTemporada()
                            ) +
                            ".txt";

                        InteligenciaEstrategica::exportar(
                            campeonato,
                            simulador,
                            caminho
                        );

                        std::cout
                            << "Plano estrategico exportado: "
                            << caminho << '\n';
                        break;
                    }

                    // ==================================
                    // INVESTIMENTOS RECOMENDADOS
                    // ==================================

                    case 24: {
                        const auto sugestoes =
                            InteligenciaEstrategica::recomendar(
                                campeonato,
                                simulador
                            );

                        if (sugestoes.empty()) {
                            std::cout
                                << "Nenhum investimento recomendado.\n";
                            break;
                        }

                        const std::size_t limite =
                            std::min<std::size_t>(
                                8,
                                sugestoes.size()
                            );

                        for (
                            std::size_t i = 0;
                            i < limite;
                            ++i
                        ) {
                            const auto& sugestao =
                                sugestoes[i];

                            std::cout
                                << (i + 1) << ". "
                                << sugestao.nomePiloto
                                << " - "
                                << sugestao.componente
                                << " (+"
                                << sugestao.incremento
                                << ") R$ "
                                << sugestao.custo << '\n';
                        }

                        const int escolha = lerInteiro(
                            "Investimento (0 cancela): ",
                            0,
                            static_cast<int>(limite)
                        );

                        if (escolha == 0) {
                            break;
                        }

                        const auto& sugestao =
                            sugestoes[
                                static_cast<std::size_t>(
                                    escolha - 1
                                )
                            ];

                        const bool efetuado =
                            InteligenciaEstrategica::aplicar(
                                campeonato,
                                simulador,
                                static_cast<std::size_t>(
                                    escolha - 1
                                )
                            );

                        if (efetuado) {
                            moral.registrarMelhoria(
                                sugestao.idPiloto
                            );
                        }

                        std::cout
                            << (efetuado
                                ? "Investimento realizado e moral atualizada.\n"
                                : "Investimento nao realizado.\n");
                        break;
                    }

                    // ==================================
                    // MORAL DA EQUIPE
                    // ==================================

                    case 25:
                        moral.sincronizar(campeonato);

                        std::cout
                            << moral.relatorio(campeonato);
                        break;

                    // ==================================
                    // REUNIAO DE MOTIVACAO
                    // ==================================

                    case 26:
                        moral.sincronizar(campeonato);

                        std::cout
                            << (
                                moral.realizarReuniao(
                                    campeonato
                                )
                                    ? "Reuniao realizada; moral elevada e despesa registrada.\n"
                                    : "Reuniao indisponivel (ja realizada, sem saldo ou GP nao pendente).\n"
                            );
                        break;

                    default:
                        break;
                }
            }
            catch (
                const std::exception& erro
            ) {
                std::cout
                    << "Operacao nao realizada: "
                    << erro.what() << '\n';
            }
        }

        std::cout
            << "Programa encerrado. "
            << "Dados de gerenciamento podem ser salvos pelo menu.\n";
    }
    catch (const std::exception& erro) {
        std::cerr
            << "Falha ao iniciar/executar o jogo: "
            << erro.what() << '\n';

        return 1;
    }

    return 0;
}
