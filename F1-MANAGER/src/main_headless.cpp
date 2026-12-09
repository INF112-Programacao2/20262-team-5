#include "Campeonato.hpp"
#include "Funcionario.hpp"
#include "HistoricoF1.hpp"
#include "Persistencia.hpp"
#include "RelatorioGerencial.hpp"
#include "EvolucaoMercedes.hpp"
#include "InteligenciaEstrategica.hpp"
#include "MoralEquipe.hpp"
#include "Gerador.hpp"
#include "ConfiguracaoHeadless.hpp"
#include <cstdlib>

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
// ABERTURA DE ARQUIVOS
// ==========================================

bool abrirArquivoSaida(std::ofstream& output, std::string path){
    
    output.exceptions(std::ios_base::failbit | std::ios_base::badbit);

    try{
        output.open(path);
    }catch(std::ios_base::failure &e){
        std::cerr << "Falha em abrir o arquivo em" << path << " | Erro: " << e.what() << std::endl;
        return false;
    }
    return true;
}

bool abrirArquivoEntrada(std::ifstream& input, std::string path){
    
    input.exceptions(std::ios_base::badbit);

    try{
        input.open(path);
        if (!input.is_open() || input.fail()) {
            throw std::ios_base::failure("Nao foi possivel abrir o input.");
        }
    }catch(std::ios_base::failure &e){
        std::cerr << "Falha em abrir o arquivo em " << path << " | Erro: " << e.what() << std::endl;
        return false;
    }
    return true;
}

// ==========================================
// FECHAMENTO DE ARQUIVOS
// ==========================================

bool fecharArquivoSaida(std::ofstream& output, std::string path){
    try{
        output.close();
    }catch(std::ios_base::failure &e){
        std::cerr << "Falha em fechar o arquivo em " << path << " | Erro: " << e.what() << std::endl;
        return false;
    }
    return true;
}

bool fecharArquivoEntrada(std::ifstream& input, std::string path){
    try{
        input.close();
    }catch(std::ios_base::failure &e){
        std::cerr << "Falha em fechar o arquivo em " << path << " | Erro: " << e.what() << std::endl;
        return false;
    }
    return true;
}

// ==========================================
// LEITURA E VALIDACAO DE ENTRADAS
// ==========================================


class EntradaInvalida : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

std::string lerTexto(
    const std::string& mensagem,
    std::ofstream& feedback,
    std::ifstream& input
) {
    feedback << mensagem << std::endl;

    std::string texto;

    try {
        if (!std::getline(input, texto)) {
            feedback << "ERRO: Fim inesperado do input." << std::endl;
            throw EntradaInvalida(
                "Arquivo de entrada encerrado inesperadamente."
            );
        }
    }
    catch (const std::ios_base::failure&) {
        feedback << "ERRO: Falha na leitura do input." << std::endl;

        throw EntradaInvalida(
            "Falha na leitura ou fim inesperado do input."
        );
    }

    if (texto.find_first_not_of(" \t\r\n") ==
        std::string::npos) {

        feedback << "ERRO: Campo vazio." << std::endl;

        throw EntradaInvalida(
            "O campo nao pode ficar vazio."
        );
    }

    return texto;
}

int lerInteiro(
    const std::string& mensagem,
    int minimo,
    int maximo,
    std::ofstream& feedback,
    std::ifstream& input
) {
    const std::string entrada =
        lerTexto(mensagem, feedback, input);

    std::istringstream fluxo(entrada);

    int valor = 0;
    char extra = '\0';

    if ((fluxo >> valor) &&
        !(fluxo >> extra) &&
        valor >= minimo &&
        valor <= maximo) {

        return valor;
    }

    const std::string erro =
        "Entrada invalida: " + entrada +
        ". Intervalo permitido: " +
        std::to_string(minimo) + " a " +
        std::to_string(maximo) + ".";

    feedback << "ERRO: " << erro << std::endl;

    throw EntradaInvalida(erro);
}

double lerValor(
    const std::string& mensagem,
    double minimo,
    double maximo,
    std::ofstream& feedback,
    std::ifstream& input
) {
    const std::string entrada =
        lerTexto(mensagem, feedback, input);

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

    const std::string erro =
        "Valor invalido: " + entrada +
        ". Intervalo permitido: " +
        std::to_string(minimo) + " a " +
        std::to_string(maximo) + ".";

    feedback << "ERRO: " << erro << std::endl;

    throw EntradaInvalida(erro);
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
    const Campeonato& campeonato,
    std::ofstream& output
) {
    output
        << "========== CALENDARIO ==========\n";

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

        output
            << std::setw(2) << (i + 1) << ". "
            << std::left
            << std::setw(23) << pista.getNome()
            << std::right
            << " | " << gp.getData()
            << " | " << nomeClima(gp.getClima())
            << " | " << estado << '\n';
    }
    output << std::endl;
}

void exibirProximaEtapa(
    const Campeonato& campeonato,
    std::ofstream& feedback
) {
    const Corrida* gp =
        campeonato.getCorridaAtual();

    if (!gp) {
        feedback << "Temporada encerrada." << std::endl;
        return;
    }

    Circuito pista = gp->getCircuito();

    feedback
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
        feedback
            << "GP concluido. Use a opcao de avancar etapa." << std::endl;
    }
}

// ==========================================
// RESULTADOS DE CORRIDA
// ==========================================

void exibirResultado(const Corrida& gp, std::ofstream& output) {
    if (gp.getEstado() != EstadoCorrida::FINALIZADA) {
        output
            << "Este GP ainda nao foi disputado.\n";
        return;
    }

    output
        << "===== RESULTADO: "
        << gp.getCircuito().getNome()
        << " =====\n";

    for (const Resultado& r : gp.getResultados()) {
        const std::string situacao =
            r.getDesclassificado() ? "DSQ" :
            (r.getCompletouCorrida() ? "OK" : "DNF");

        output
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
    output << std::endl;
}

void exibirUltimoResultado(
    const Campeonato& campeonato,
    std::ofstream& output,
    std::ofstream& feedback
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
            feedback
                << "Nenhuma corrida disputada ate agora." << std::endl;
            return;
        }

        --indice;
    }

    exibirResultado(
        campeonato.getCorrida(indice),
        output
    );
}

// ==========================================
// CLASSIFICACAO
// ==========================================

void exibirClassificacao(
    const Campeonato& campeonato,
    bool construtores,
    std::ofstream& output
) {
    const ClassificacaoCampeonato tabela =
        campeonato.calcularClassificacao();

    if (construtores) {
        output
            << "===== CONSTRUTORES =====\n";

        int posicao = 1;

        for (const PosicaoEquipe& item :
             tabela.equipes) {
            output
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
        output
            << "===== PILOTOS =====\n";

        int posicao = 1;

        for (const PosicaoPiloto& item :
             tabela.pilotos) {
            output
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
    output << std::endl;
}

// ==========================================
// GARAGEM MERCEDES
// ==========================================

void exibirCarros(
    EquipeControlavel& mercedes,
    std::ofstream& output
) {
    output
        << "===== GARAGEM MERCEDES =====\n";

    for (
        const Piloto* piloto :
        mercedes.listarPilotos()
    ) {
        const Carro& carro =
            piloto->getCarro();

        output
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
    output << std::endl;
}

Piloto& escolherPiloto(
    EquipeControlavel& mercedes,
    std::ofstream& feedback,
    std::ifstream& input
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
        feedback
            << (i + 1) << ". "
            << pilotos[i]->getNome() << std::endl;
    }

    const int opcao = lerInteiro(
        "Selecione o piloto: ",
        1,
        static_cast<int>(pilotos.size()),
        feedback,
        input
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
    MoralEquipe& moral,
    std::ofstream& output,
    std::ofstream& feedback,
    std::ifstream& input
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    Piloto& piloto =
        escolherPiloto(mercedes, feedback, input);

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
        feedback
            << "\n1. Motor      (+2 pontos, custo 500000)\n"
            << "2. Freio      (+2 pontos, custo 250000)\n"
            << "3. Suspensao  (+2 pontos, custo 300000)\n"
            << "4. Chassi     (+2 pontos, custo 400000)\n"
            << "0. Voltar" << std::endl;

        const int opcao = lerInteiro(
            "Componente: ", 0, 4, feedback, input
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

        if(realizada){
            feedback << "Melhoria concluida!" << std::endl;
        }else{
            feedback << "Compra recusada: saldo insuficiente ou peca no limite." << std::endl;
        }

        exibirCarros(mercedes, output);
    }
}

// ==========================================
// MANUTENCAO DOS CARROS
// ==========================================

void realizarManutencao(
    Campeonato& campeonato,
    MoralEquipe& moral,
    std::ofstream& output,
    std::ofstream& feedback,
    std::ifstream& input
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    Piloto& piloto =
        escolherPiloto(mercedes, feedback, input);

    feedback
        << "Condicao atual: "
        << piloto.getCarro().getCondicao()
        << "%\n"
        << "1. Revisao leve  (+10 pontos, custo 100000)\n"
        << "2. Revisao media (+25 pontos, custo 250000)\n"
        << "3. Revisao total (+50 pontos, custo 500000)" << std::endl;

    const int opcao = lerInteiro(
        "Manutencao: ", 1, 3, feedback, input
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

    if(realizada){
        feedback << "Manutencao concluida!" << std::endl;
    }else{
        feedback << "Manutencao recusada: saldo insuficiente ou carro conservado." << std::endl;
    }

    exibirCarros(mercedes, output);
}

// ==========================================
// CONTRATACAO DE FUNCIONARIOS
// ==========================================

void contratarFuncionario(
    Campeonato& campeonato,
    MoralEquipe& moral,
    std::vector<std::string>& contratados,
    int& proximoId,
    std::ofstream& feedback,
    std::ifstream& input
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    while (true) {
        feedback
            << "\n1. Engenheiro\n"
            << "2. Mecanico\n"
            << "3. Estrategista\n"
            << "4. Chefe de equipe\n"
            << "0. Voltar" << std::endl;

        const int cargo = lerInteiro(
            "Cargo: ", 0, 4, feedback, input
        );

        if (cargo == 0) {
            break;
        }

        const std::string nome =
            lerTexto("Nome: ", feedback, input);

        const int idade = lerInteiro(
            "Idade (18 a 100): ", 18, 100, feedback, input
        );

        const double salario = lerValor(
            "Salario mensal (1000 a 1000000): ",
            1000.0,
            1000000.0,
            feedback,
            input
        );

        // Todo funcionario contratado comeca sem tempo de servico.
        const int tempo = 0;

        const Contrato contrato(
            12, salario, 0.0
        );

        while (mercedes.buscarFuncionario("F" + std::to_string(proximoId))) {
            ++proximoId;
        }
        const std::string id =
            "F" + std::to_string(proximoId);

        std::unique_ptr<Funcionario> funcionario;

        if (cargo == 1) {
            const std::string especialidade =
                lerTexto("Especialidade: ", feedback, input);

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
                0, 100,
                feedback,
                input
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
                0, 50,
                feedback,
                input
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
                0, 50,
                feedback,
                input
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

        feedback
            << "Funcionario contratado! ID: "
            << id
            << ". O salario entrara na folha mensal." << std::endl;
    }
}

// ==========================================
// CONSULTA DE FUNCIONARIOS
// ==========================================

void exibirFuncionarios(
    const EquipeControlavel& mercedes,
    const std::vector<std::string>& contratados,
    std::ofstream& output,
    std::ofstream& feedback
) {
    output
        << "===== FUNCIONARIOS MERCEDES =====\n";

    if (contratados.empty()) {
        feedback
            << "Nenhum funcionario contratado." << std::endl;
    }

    for (const std::string& id : contratados) {
        const Funcionario* funcionario =
            mercedes.buscarFuncionario(id);

        if (funcionario != nullptr) {
            output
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

    output
        << "Total de funcionarios: "
        << mercedes.quantidadeFuncionarios()
        << '\n'
        << "Folha salarial total (pilotos + funcionarios): "
        << mercedes.folhaSalarialMensal()
        << '\n'
        << "Bonus estrategico: "
        << mercedes.calcularBonusEstrategia()
        << '\n';

    output << std::endl;
}

// ==========================================
// PAGAMENTO DE SALARIOS
// ==========================================

void pagarSalarios(
    Campeonato& campeonato,
    MoralEquipe& moral,
    std::ofstream& feedback
) {
    EquipeControlavel& mercedes =
        campeonato.getMercedes();

    const std::string competencia =
        dataReferencia(campeonato).substr(0, 7);

    feedback
        << "Competencia: " << competencia
        << " | Folha: "
        << mercedes.folhaSalarialMensal()
        << std::endl;

    if (mercedes.folhaJaPaga(competencia)) {
        feedback
            << "Esta competencia ja foi paga." << std::endl;
        return;
    }

    if (mercedes.pagarFolhaMensal(competencia)) {
        moral.registrarPagamentoSalarios();

        feedback
            << "Folha paga! Novo saldo: "
            << mercedes.getFinanceiro().getSaldo()
            << std::endl;
    }
    else {
        feedback
            << "Pagamento nao realizado: saldo insuficiente ou folha vazia." << std::endl;
    }
}

// ==========================================
// FINANCEIRO
// ==========================================

void exibirFinanceiro(
    const EquipeControlavel& mercedes,
    std::ofstream& output
) {
    const Financeiro& financeiro =
        mercedes.getFinanceiro();

    output
        << "===== FINANCEIRO MERCEDES =====\n"
        << "Orcamento inicial: "
        << financeiro.getOrcamento() << '\n'
        << "Saldo atual: "
        << financeiro.getSaldo() << '\n'
        << "Receitas: "
        << financeiro.getReceitasTotais() << '\n'
        << "Despesas: "
        << financeiro.getDespesasTotais() << '\n'
        << std::endl
        << std::endl
        << "===== HISTORICO DE TRANSACOES =====" << std::endl;

    if (financeiro.quantidadeTransacoes() == 0) {
        output
            << "Sem transacoes registradas.\n";
    }
    else {
        mercedes.gerenciarFinanceiro(output);
    }
    output << std::endl;
}

// ==========================================
// HISTORICO REAL DE CORRIDAS
// ==========================================

void exibirHistoricoF1(std::ofstream& output, std::ofstream&feedback, std::ifstream& input) {
    BancoHistoricoF1 historico;

    try {
        historico.carregar();
    }
    catch (const std::exception& erro) {
        feedback
            << "Historico indisponivel: " << erro.what() << '\n'
            << "Execute make importar-historico para preparar os dados." << std::endl;
        throw;
    }

    output
        << "===== HISTORICO F1: 2022-2025 =====\n"
        << "GPs registrados: "
        << historico.quantidadeGps() << '\n'
        << "Resultados individuais: "
        << historico.quantidadeResultados() << '\n';

    const ResumoHistorico mercedes =
        historico.resumirEquipe("mercedes");

    output
        << "Pontos da Mercedes em GPs: "
        << mercedes.pontos << '\n';

    output
        << "Alguns IDs: 63 Russell, 12 Antonelli, "
        << "3 Verstappen, 1 Norris, 81 Piastri.\n";

    const std::string id =
        lerTexto("ID do piloto: ", feedback, input);

    const ResumoHistorico resumo =
        historico.resumirPiloto(id);

    if (resumo.gps == 0) {
        output
            << "Nenhum resultado encontrado para esse piloto.\n";
        return;
    }

    output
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

        output << std::endl;
}

// ==========================================
// ESTRATEGIA DE PNEUS DA MERCEDES
// ==========================================

void planejarPneusMercedes(
    Campeonato& campeonato,
    SimuladorDesempenho& simulador,
    std::ofstream& feedback,
    std::ifstream& input
) {
    const Corrida* corrida =
        campeonato.getCorridaAtual();

    if (corrida == nullptr ||
        corrida->getEstado() != EstadoCorrida::NAO_INICIADA) {
        feedback
            << "Nao ha GP pendente para planejar." << std::endl;
        return;
    }

    Piloto& piloto =
        escolherPiloto(campeonato.getMercedes(), feedback, input);

    feedback
        << "\n===== PLANO DE PNEUS: "
        << piloto.getNome() << " =====\n"
        << "Clima previsto: "
        << nomeClima(corrida->getClima()) << '\n'
        << "1. Macio\n"
        << "2. Medio\n"
        << "3. Duro\n"
        << "4. Intermediario\n"
        << "5. Chuva" << std::endl;

    const auto inicial =
        static_cast<CompostoPneu>(
            lerInteiro(
                "Pneu de largada: ", 1, 5, feedback, input
            )
        );

    const auto depois =
        static_cast<CompostoPneu>(
            lerInteiro(
                "Pneu apos a parada: ", 1, 5, feedback, input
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
        throw EntradaInvalida(
            "Em pista seca, escolha dois compostos secos diferentes."
        );
    }

    const int minimo =
        seco && voltas >= 2 ? 1 : 0;

    const int maximo =
        voltas >= 2 ? voltas - 1 : 0;

    feedback
        << "A parada ocorre depois da volta escolhida." << std::endl;

    if (minimo == 0) {
        feedback
            << "Use zero para nao programar uma parada." << std::endl;
    }

    const int voltaParada = lerInteiro(
        "Volta da parada: ",
        minimo,
        maximo,
        feedback,
        input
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

    feedback
        << "Plano registrado para "
        << piloto.getNome() << ": "
        << nomeCompostoPneu(inicial)
        << std::endl;

    if (voltaParada > 0) {
        feedback
            << " -> "
            << nomeCompostoPneu(depois)
            << " depois da volta "
            << voltaParada
            << std::endl;
    }
    else {
        feedback
            << " sem parada programada" << std::endl;
    }

    feedback
        << ".\n"
        << "O plano vale apenas para o proximo GP." << std::endl;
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
    const Campeonato& campeonato,
    std::ofstream& feedback
) {
    feedback
        << "\n+====================================================+\n"
        << "|          MERCEDES-AMG PETRONAS F1 MANAGER          |\n"
        << "|                 TEMPORADA "
        << campeonato.getTemporada()
        << "                 |\n"
        << "+====================================================+" << std::endl;

    const Corrida* gp =
        campeonato.getCorridaAtual();

    if (gp != nullptr) {
        feedback
            << "| PROXIMO GP: "
            << gp->getCircuito().getNome()
            << " (etapa "
            << (campeonato.getEtapaAtual() + 1)
            << '/'
            << campeonato.quantidadeEtapas()
            << ")" << std::endl;
    }
    else {
        feedback
            << "| TEMPORADA FINALIZADA" << std::endl;
    }

    feedback
        << "| SALDO: R$ "
        << std::fixed
        << std::setprecision(2)
        << campeonato.getMercedes()
               .getFinanceiro()
               .getSaldo()
        << "\n"
        << "+----------------------------------------------------+" << std::endl;

    exibirProximaEtapa(campeonato, feedback);

    feedback
        << "+----------------------------------------------------+\n"
        << "|                   MENU PRINCIPAL                   |\n"
        << "+----------------------------------------------------+\n";

    for (std::size_t i = 0; i < 7; ++i) {
        feedback
            << "| [" << (i + 1) << "] "
            << GRUPOS[i].nome
            << std::endl;
    }

    feedback
        << "| [0] Sair\n"
        << "+====================================================+" << std::endl;
}

// ==========================================
// SUBMENUS
// ==========================================

// Retorna o ID do comando escolhido.
// Retorna -1 quando o usuario deseja voltar.
int abrirSubmenu(
    const GrupoMenu& grupo,
    std::ofstream& feedback,
    std::ifstream& input
) {
    while (true) {
        feedback
            << "\n+====================================================+\n"
            << "| " << grupo.nome << '\n'
            << "+----------------------------------------------------+" << std::endl;

        for (
            std::size_t i = 0;
            i < grupo.quantidade;
            ++i
        ) {
            feedback
                << "| [" << (i + 1) << "] "
                << grupo.opcoes[i].nome
                << std::endl;
        }

        feedback
            << "| [0] Voltar ao menu principal\n"
            << "+====================================================+" << std::endl;

        const int escolha = lerInteiro(
            "Escolha: ",
            0,
            static_cast<int>(grupo.quantidade),
            feedback,
            input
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
    const Campeonato& campeonato,
    std::ofstream&feedback,
    std::ifstream& input
) {
    while (true) {
        exibirPainelPrincipal(campeonato, feedback);

        const int categoria = lerInteiro(
            "Selecione uma categoria: ",
            0,
            7,
            feedback,
            input
        );

        if (categoria == 0) {
            return 0;
        }

        const int comando = abrirSubmenu(
            GRUPOS[
                static_cast<std::size_t>(categoria - 1)
            ],
            feedback,
            input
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

int executarHeadless(const ConfiguracaoHeadless& config) {

    //=======================================
    // CONSTRUCAO DO INPUT
    //=======================================
    std::filesystem::create_directories("in-out/input");
    std::filesystem::create_directories("in-out/output");
    const std::string caminhoEntrada = config.modo == ModoHeadless::Arquivo
        ? config.arquivoEntrada : "in-out/input/gerado.txt";
    if (config.modo == ModoHeadless::Arquivo) {
        if (!std::filesystem::is_regular_file(caminhoEntrada)) {
            throw std::runtime_error("Arquivo de entrada inexistente: " + caminhoEntrada);
        }
        for (const auto& item : std::filesystem::directory_iterator("in-out/output")) {
            if (std::filesystem::equivalent(caminhoEntrada, item.path())) {
                throw std::runtime_error("A entrada nao pode ser um arquivo de saida.");
            }
        }
    }
    std::srand(config.semente);
    Gerador gerar;
    std::ofstream descricaoInput;
    if (!abrirArquivoSaida(descricaoInput, "in-out/output/descricaoInput.txt")) return 1;
    if (config.modo != ModoHeadless::Arquivo) {
        std::ofstream criarInput;
        if (!abrirArquivoSaida(criarInput, caminhoEntrada)) return 1;
        if (config.modo == ModoHeadless::Temporada) {
            gerar.gerarSequencia(criarInput, descricaoInput);
        } else {
            gerar.gerarSequenciaAleatoria(criarInput, descricaoInput);
        }
        if (!fecharArquivoSaida(criarInput, caminhoEntrada)) return 1;
    } else {
        descricaoInput << "Entrada fornecida: " << caminhoEntrada << '\n';
    }
    if (!fecharArquivoSaida(descricaoInput, "in-out/output/descricaoInput.txt")) return 1;

    //=======================================
    // FIM DA CONSTRUCAO DO INPUT
    //=======================================

    //Abertura de arquivos
    std::ifstream input;
    if(!abrirArquivoEntrada(input, caminhoEntrada)) return 1;

    std::ofstream feedback;
    if(!abrirArquivoSaida(feedback, "in-out/output/feedback.txt")) return 1;

    std::ofstream calendario;
    if(!abrirArquivoSaida(calendario, "in-out/output/calendario.txt")) return 1;

    std::ofstream resultado;
    if(!abrirArquivoSaida(resultado, "in-out/output/resultado.txt")) return 1;

    std::ofstream classificacao;
    if(!abrirArquivoSaida(classificacao, "in-out/output/classificacao.txt")) return 1;

    std::ofstream carros;
    if(!abrirArquivoSaida(carros, "in-out/output/carros.txt")) return 1;

    std::ofstream funcionarios;
    if(!abrirArquivoSaida(funcionarios, "in-out/output/funcionarios.txt")) return 1;

    std::ofstream financeiro;
    if(!abrirArquivoSaida(financeiro, "in-out/output/financeiro.txt")) return 1;

    std::ofstream historico;
    if(!abrirArquivoSaida(historico, "in-out/output/historico.txt")) return 1;

    std::ofstream inteligencia;
    if(!abrirArquivoSaida(inteligencia, "in-out/output/inteligencia.txt")) return 1;

    std::ofstream relatorio;
    if(!abrirArquivoSaida(relatorio, "in-out/output/relatorio.txt")) return 1;

    try {
        Campeonato campeonato(2026);

        campeonato.carregarDadosPredefinidos();

        SimuladorDesempenho simulador(config.semente);
        EvolucaoMercedes evolucao;
        MoralEquipe moral(campeonato);

        // A base historica e opcional.
        try {
            BancoHistoricoF1 historico;

            historico.carregar();
            simulador.configurarHistorico(historico);

            feedback
                << "Calibracao historica de 2022-2025 ativada." << std::endl;
        }
        catch (const std::exception& erro) {
            feedback
                << "Historico nao aplicado: "
                << erro.what() << '\n'
                << "O campeonato usara os atributos originais." << std::endl;
        }

        // IDs dos funcionarios contratados pelo menu.
        std::vector<std::string> contratados;

        int proximoIdFuncionario = 1;
        restaurarIdsFuncionarios(campeonato, contratados, proximoIdFuncionario);

        feedback
            << "Bem-vindo ao F1 Manager!\n"
            << "Mercedes e a unica equipe controlavel.\n"
            << "Os atributos e os resultados do campeonato sao ficticios." << std::endl;

        while (true) {
            // A navegacao retorna o comando original.
            const int opcao =
                selecionarComando(campeonato, feedback, input);

            if (opcao == 0) {
                break;
            }

            try {
                switch (opcao) {

                    // ==================================
                    // CAMPEONATO
                    // ==================================

                    case 1:
                        exibirCalendario(campeonato, calendario);
                        break;

                    case 2: {
                        const Corrida* atual =
                            campeonato.getCorridaAtual();

                        if (atual == nullptr) {
                            feedback
                                << "A temporada ja terminou." << std::endl;
                        }
                        else if (
                            atual->getEstado() ==
                            EstadoCorrida::FINALIZADA
                        ) {
                            feedback
                                << "GP ja disputado. "
                                << "Avance para a proxima etapa." << std::endl;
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
                                feedback
                                    << "Evolucao dos carros registrada." << std::endl;
                            }

                            exibirResultado(
                                campeonato.getCorrida(
                                    campeonato.getEtapaAtual()
                                ),
                                resultado
                            );
                        }

                        break;
                    }

                    case 3:
                        campeonato.avancarEtapa();

                        if (
                            campeonato.temporadaFinalizada()
                        ) {
                            feedback
                                << "\nTEMPORADA ENCERRADA!" << std::endl;

                            exibirClassificacao(
                                campeonato,
                                false,
                                classificacao
                            );

                            exibirClassificacao(
                                campeonato,
                                true,
                                classificacao
                            );
                        }
                        else {
                            feedback
                                << "Etapa avancada com sucesso." << std::endl;
                        }

                        break;

                    case 4:
                        exibirUltimoResultado(campeonato, resultado, feedback);
                        break;

                    case 5:
                        exibirClassificacao(
                            campeonato,
                            false,
                            classificacao
                        );
                        break;

                    case 6:
                        exibirClassificacao(
                            campeonato,
                            true,
                            classificacao
                        );
                        break;

                    // ==================================
                    // GARAGEM
                    // ==================================

                    case 7:
                        exibirCarros(
                            campeonato.getMercedes(),
                            carros
                        );
                        break;

                    case 8:
                        melhorarCarro(
                            campeonato,
                            moral,
                            carros,
                            feedback,
                            input
                        );
                        break;

                    case 9:
                        realizarManutencao(
                            campeonato,
                            moral,
                            carros,
                            feedback,
                            input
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
                            proximoIdFuncionario,
                            feedback,
                            input
                        );
                        break;

                    case 11:
                        exibirFuncionarios(
                            campeonato.getMercedes(),
                            contratados,
                            funcionarios,
                            feedback
                        );
                        break;

                    case 12:
                        pagarSalarios(
                            campeonato,
                            moral,
                            feedback
                        );
                        break;

                    // ==================================
                    // FINANCEIRO
                    // ==================================

                    case 13:
                        exibirFinanceiro(
                            campeonato.getMercedes(),
                            financeiro
                        );
                        break;

                    // ==================================
                    // HISTORICO
                    // ==================================

                    case 14:
                        exibirHistoricoF1(historico, feedback, input);
                        break;

                    // ==================================
                    // ESTRATEGIAS
                    // ==================================

                    case 15:
                        planejarPneusMercedes(
                            campeonato,
                            simulador,
                            feedback,
                            input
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

                        feedback
                            << "Gerenciamento, evolucao e moral salvos." << std::endl;
                        break;

                    // ==================================
                    // CARREGAR
                    // ==================================

                    case 17: {
                        const std::string confirmacao =
                            lerTexto(
                                "Carregar substitui os dados atuais. "
                                "Confirmar (S/N)? ",
                                feedback,
                                input
                            );

                        if (confirmacao != "S" && confirmacao != "s" &&
                            confirmacao != "N" && confirmacao != "n") {
                            throw EntradaInvalida("Confirmacao invalida. Use S ou N.");
                        }

                        if (confirmacao == "N" || confirmacao == "n") {
                            feedback
                                << "Operacao cancelada." << std::endl;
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
                                feedback
                                    << "Save sem historico de evolucao." << std::endl;
                            }
                        }
                        catch (
                            const std::exception& erro
                        ) {
                            evolucao =
                                EvolucaoMercedes{};

                            feedback
                                << "Evolucao ignorada: "
                                << erro.what() << std::endl;
                        }

                        try {
                            if (
                                !moral.carregar(campeonato)
                            ) {
                                feedback
                                    << "Save antigo: moral inicializada." << std::endl;
                            }
                        }
                        catch (
                            const std::exception& erro
                        ) {
                            moral =
                                MoralEquipe(campeonato);

                            feedback
                                << "Moral reiniciada: "
                                << erro.what() << std::endl;
                        }

                        restaurarIdsFuncionarios(
                            campeonato,
                            contratados,
                            proximoIdFuncionario
                        );

                        feedback
                            << "Dados recuperados com sucesso." << std::endl;
                        break;
                    }

                    // ==================================
                    // RELATORIO GERENCIAL
                    // ==================================

                    case 18:
                        relatorio
                            << RelatorioGerencial::gerar(
                                campeonato
                            );
                        relatorio << std::endl;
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

                        feedback
                            << "Relatorio exportado para: "
                            << caminho << '\n';
                        break;
                    }

                    // ==================================
                    // EVOLUCAO DOS CARROS
                    // ==================================

                    case 20:
                        carros
                            << evolucao.relatorio();
                        
                        carros << std::endl;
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

                        arquivo.close();
                        if (!arquivo) {
                            throw std::ios_base::failure("Falha ao fechar relatorio de evolucao.");
                        }

                        feedback
                            << "Evolucao exportada: "
                            << caminho << std::endl;
                        break;
                    }

                    // ==================================
                    // INTELIGENCIA ESTRATEGICA
                    // ==================================

                    case 22:
                        inteligencia
                            << InteligenciaEstrategica::gerar(
                                campeonato,
                                simulador
                            );
                        inteligencia << std::endl;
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

                        feedback
                            << "Plano estrategico exportado: "
                            << caminho << std::endl;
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
                            feedback
                                << "Nenhum investimento recomendado." << std::endl;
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

                            feedback
                                << (i + 1) << ". "
                                << sugestao.nomePiloto
                                << " - "
                                << sugestao.componente
                                << " (+"
                                << sugestao.incremento
                                << ") R$ "
                                << sugestao.custo << std::endl;
                        }

                        const int escolha = lerInteiro(
                            "Investimento (0 cancela): ",
                            0,
                            static_cast<int>(limite),
                            feedback,
                            input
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
                        
                        if(efetuado){
                            feedback << "Investimento realizado e moral atualizada." << std::endl;
                        }else{
                            feedback << "Investimento nao realizado." << std::endl;
                        }

                        break;
                    }

                    // ==================================
                    // MORAL DA EQUIPE
                    // ==================================

                    case 25:
                        moral.sincronizar(campeonato);

                        funcionarios
                            << moral.relatorio(campeonato);
                        funcionarios << std::endl;
                        break;
                        

                    // ==================================
                    // REUNIAO DE MOTIVACAO
                    // ==================================

                    case 26:
                        moral.sincronizar(campeonato);

                        if(moral.realizarReuniao(campeonato)){
                            feedback << "Reuniao realizada; moral elevada e despesa registrada." << std::endl;
                        }else{
                            feedback << "Reuniao indisponivel (ja realizada, sem saldo ou GP nao pendente)." << std::endl;
                        }

                        break;

                    default:
                        throw std::logic_error("Comando interno desconhecido.");
                }
            }
            catch (const EntradaInvalida&) {
                throw;
            }
            catch (const std::ios_base::failure&) {
                throw;
            }
            catch (const std::exception& erro) {
                feedback
                    << "Operacao nao realizada: "
                    << erro.what() << std::endl;

                if (config.modo != ModoHeadless::Aleatorio) {
                    throw;
                }
            }
        }

        // O arquivo fornecido deve terminar apos a opcao de saida.
        if (config.modo == ModoHeadless::Arquivo) {
            std::string restante;
            while (std::getline(input, restante)) {
                if (restante.find_first_not_of(" \\t\\r\\n") !=
                    std::string::npos) {
                    throw EntradaInvalida(
                        "Comando apos a opcao de saida: " + restante
                    );
                }
            }

            if (!input.eof()) {
                throw std::runtime_error("Falha ao verificar o fim do input.");
            }
            input.clear();
        }

        if (config.modo == ModoHeadless::Temporada) {
            if (!campeonato.temporadaFinalizada()) {
                throw std::runtime_error("A temporada nao foi concluida.");
            }

            // Registra o estado final do calendario.
            calendario << "\n===== CALENDARIO FINAL DA TEMPORADA =====\n";
            exibirCalendario(campeonato, calendario);
        }
        feedback
            << "Programa encerrado. "
            << "Dados de gerenciamento podem ser salvos pelo menu." << std::endl;
    }
    catch (const std::exception& erro) {
        std::cerr
            << "Falha ao iniciar/executar o jogo: "
            << erro.what() << std::endl;

        try {
            feedback << "ERRO FATAL: " << erro.what() << std::endl;
        }
        catch (const std::ios_base::failure& falha) {
            std::cerr << "Falha ao registrar o erro: "
                      << falha.what() << std::endl;
        }

        return 1;
    }

    //Fechamento de arquivos
    if(!fecharArquivoEntrada(input, caminhoEntrada)) return 1;
    if(!fecharArquivoSaida(feedback, "in-out/output/feedback.txt")) return 1;
    if(!fecharArquivoSaida(calendario, "in-out/output/calendario.txt")) return 1;
    if(!fecharArquivoSaida(resultado, "in-out/output/resultado.txt")) return 1;
    if(!fecharArquivoSaida(classificacao, "in-out/output/classificacao.txt")) return 1;
    if(!fecharArquivoSaida(carros, "in-out/output/carros.txt")) return 1;
    if(!fecharArquivoSaida(funcionarios, "in-out/output/funcionarios.txt")) return 1;
    if(!fecharArquivoSaida(financeiro, "in-out/output/financeiro.txt")) return 1;
    if(!fecharArquivoSaida(historico, "in-out/output/historico.txt")) return 1;
    if(!fecharArquivoSaida(inteligencia, "in-out/output/inteligencia.txt")) return 1;
    if(!fecharArquivoSaida(relatorio, "in-out/output/relatorio.txt")) return 1;

    return 0;
}

int main(int argc, char* argv[]) {
    try {
        const auto config =
            ConfiguracaoHeadless::lerArgumentos(argc, argv);

        if (config.exibirAjuda) {
            ConfiguracaoHeadless::mostrarAjuda();
            return 0;
        }

        const int resultado = executarHeadless(config);

        if (resultado != 0) {
            return resultado;
        }

        std::cout
            << "===== MERCEDES F1 MANAGER | HEADLESS =====\n";

        switch (config.modo) {
            case ModoHeadless::Temporada:
                std::cout
                    << "Modo: Temporada completa\n"
                    << "[OK] Temporada concluida\n";
                break;

            case ModoHeadless::Aleatorio:
                std::cout
                    << "Modo: Acoes aleatorias\n";
                break;

            case ModoHeadless::Arquivo:
                std::cout
                    << "Modo: Arquivo de entrada\n"
                    << "Entrada: "
                    << config.arquivoEntrada << '\n';
                break;
        }

        std::cout
            << "Seed: " << config.semente << '\n'
            << "[OK] Arquivos de saida gravados\n"
            << "Saida: in-out/output/\n"
            << "Consulte feedback.txt para detalhes das operacoes.\n"
            << "EXECUCAO CONCLUIDA.\n";

        return resultado;

    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
        return 1;
    }
}
