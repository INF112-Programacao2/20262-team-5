
#include "Persistencia.hpp"

#include "Campeonato.hpp"
#include "RegraPontuacao.hpp"
#include "SimuladorDesempenho.hpp"
#include "funcionario.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
namespace fs = std::filesystem;

void exigir(bool valido, const std::string& detalhe) {
    if (!valido) {
        throw std::runtime_error("Arquivo de gerenciamento invalido: " + detalhe);
    }
}

void lerEtiqueta(std::istream& entrada, const std::string& esperado) {
    std::string lido;
    exigir(static_cast<bool>(entrada >> lido) && lido == esperado,
           "esperado " + esperado);
}

std::size_t lerQuantidade(std::istream& entrada, std::size_t limite) {
    std::size_t valor = 0;
    exigir(static_cast<bool>(entrada >> valor) && valor <= limite,
           "quantidade invalida");
    return valor;
}

void conferirNumero(double valor, double minimo, double maximo) {
    exigir(std::isfinite(valor) && valor >= minimo && valor <= maximo,
           "numero fora do intervalo");
}

bool proximo(double a, double b) {
    return std::abs(a - b) <= 0.001 + 1e-10 * std::max(std::abs(a), std::abs(b));
}

void escreverFuncionario(std::ostream& saida, const Funcionario& f) {
    std::string atributo;
    if (const auto* eng = dynamic_cast<const Engenheiro*>(&f)) {
        atributo = eng->getEspecialidade();
    } else if (const auto* mec = dynamic_cast<const Mecanico*>(&f)) {
        atributo = std::to_string(mec->getNivelHabilidade());
    } else if (const auto* es = dynamic_cast<const Estrategista*>(&f)) {
        atributo = std::to_string(es->getExperiencia());
    } else if (const auto* chefe = dynamic_cast<const ChefeEquipe*>(&f)) {
        atributo = std::to_string(chefe->getExperiencia());
    } else {
        throw std::logic_error("Cargo nao suportado no salvamento.");
    }

    const Contrato& c = f.getContrato();
    saida << "FUNCIONARIO " << std::quoted(f.getId()) << ' '
          << std::quoted(f.getNome()) << ' ' << f.getIdade() << ' '
          << std::quoted(f.getCargo()) << ' ' << c.getDuracao() << ' '
          << c.getSalario() << ' ' << c.getRescisao() << ' '
          << f.getTempoDeServico() << ' ' << std::quoted(atributo) << '\n';
}

std::unique_ptr<Funcionario> lerFuncionario(std::istream& entrada) {
    lerEtiqueta(entrada, "FUNCIONARIO");
    std::string id, nome, cargo, atributo;
    int idade = 0, duracao = 0, tempo = 0;
    double salario = 0.0, rescisao = 0.0;
    exigir(static_cast<bool>(entrada >> std::quoted(id) >> std::quoted(nome)
           >> idade >> std::quoted(cargo) >> duracao >> salario >> rescisao
           >> tempo >> std::quoted(atributo)), "funcionario incompleto");
    exigir(!id.empty() && !nome.empty() && idade >= 18 && idade <= 100 &&
           tempo >= 0 && tempo <= 100, "dados do funcionario");
    conferirNumero(salario, 0.0, 1e12);
    conferirNumero(rescisao, 0.0, 1e12);
    Contrato contrato(duracao, salario, rescisao);

    if (cargo == "Engenheiro") {
        return std::make_unique<Engenheiro>(nome, id, idade, contrato,
                                             tempo, atributo);
    }

    std::istringstream leitor(atributo);
    int numero = 0;
    char extra = '\0';
    exigir(static_cast<bool>(leitor >> numero) && !(leitor >> extra),
           "especializacao numerica invalida");
    if (cargo == "Mecanico") {
        return std::make_unique<Mecanico>(nome, id, idade, contrato,
                                           tempo, numero);
    }
    if (cargo == "Estrategista") {
        return std::make_unique<Estrategista>(nome, id, idade, contrato,
                                               tempo, numero);
    }
    if (cargo == "ChefeEquipe") {
        return std::make_unique<ChefeEquipe>(nome, id, idade, contrato,
                                              tempo, numero);
    }
    throw std::runtime_error("Cargo desconhecido: " + cargo);
}

Piloto* buscarPiloto(Campeonato& campeonato, const std::string& id) {
    for (std::size_t i = 0; i < campeonato.quantidadeEquipes(); ++i) {
        if (Piloto* piloto = campeonato.getEquipe(i).buscarPiloto(id)) {
            return piloto;
        }
    }
    return nullptr;
}

} // namespace

// ==========================================
// PILOTOS, CARROS E EQUIPES
// ==========================================

void Persistencia::escreverPiloto(std::ostream& saida, const Piloto& piloto) {
    const Carro& carro = piloto.getCarro();
    const Contrato& contrato = piloto.getContrato();

    saida << "PILOTO " << std::quoted(piloto.getId()) << ' '
          << std::quoted(piloto.getNome()) << ' ' << piloto.getIdade() << ' '
          << piloto.getHabilidade() << ' ' << piloto.getConsistencia() << ' '
          << piloto.getTitulos() << ' ' << piloto.getVitorias() << ' '
          << piloto.getPontos() << ' ' << contrato.getDuracao() << ' '
          << contrato.getSalario() << ' ' << contrato.getRescisao() << ' '
          << std::quoted(carro.getModelo()) << ' ' << carro.getAno() << ' '
          << carro.getCombustivel() << ' ' << carro.getCondicao() << ' '
          << carro.qualidadeMotor() << ' ' << carro.qualidadeFreio() << ' '
          << carro.qualidadeSuspensao() << ' ' << carro.qualidadeChassi() << '\n';
}

Piloto Persistencia::lerPiloto(std::istream& entrada) {
    lerEtiqueta(entrada, "PILOTO");
    std::string id, nome, modelo;
    int idade = 0, titulos = 0, vitorias = 0, pontos = 0, duracao = 0, ano = 0;
    double habilidade = 0.0, consistencia = 0.0, salario = 0.0, rescisao = 0.0;
    double combustivel = 0.0, condicao = 0.0, motor = 0.0, freio = 0.0;
    double suspensao = 0.0, chassi = 0.0;

    exigir(static_cast<bool>(entrada >> std::quoted(id) >> std::quoted(nome)
           >> idade >> habilidade >> consistencia >> titulos >> vitorias
           >> pontos >> duracao >> salario >> rescisao >> std::quoted(modelo)
           >> ano >> combustivel >> condicao >> motor >> freio >> suspensao
           >> chassi), "dados de piloto/carros");
    exigir(!id.empty() && !nome.empty() && idade >= 18 && idade <= 100 &&
           titulos >= 0 && vitorias >= 0 && pontos >= 0, "piloto invalido");
    conferirNumero(habilidade, 0.0, 100.0);
    conferirNumero(consistencia, 0.0, 100.0);
    conferirNumero(salario, 0.0, 1e12);
    conferirNumero(rescisao, 0.0, 1e12);
    conferirNumero(combustivel, 0.0, 1e6);
    conferirNumero(condicao, 0.0, 100.0);

    Carro carro(modelo, ano, combustivel, f1::Motor(motor), f1::Freio(freio),
                f1::Suspensao(suspensao), f1::Chassi(chassi));
    if (condicao < 100.0) {
        carro.desgastar(100.0 - condicao);
    }

    Piloto piloto(nome, id, idade, carro, duracao, salario, rescisao,
                  habilidade, consistencia);
    piloto.setTitulos(titulos);
    piloto.setVitorias(vitorias);
    piloto.setPontos(pontos);
    return piloto;
}

void Persistencia::escreverEquipe(std::ostream& saida, const Equipe& equipe) {
    const auto pilotos = equipe.listarPilotos();
    const auto funcionarios = equipe.listarFuncionarios();
    saida << "EQUIPE " << std::quoted(equipe.getNome()) << ' '
          << pilotos.size() << ' ' << funcionarios.size() << '\n';
    for (const Piloto* piloto : pilotos) {
        escreverPiloto(saida, *piloto);
    }
    for (const Funcionario* funcionario : funcionarios) {
        escreverFuncionario(saida, *funcionario);
    }
}

void Persistencia::lerEquipe(std::istream& entrada, Equipe& equipe) {
    lerEtiqueta(entrada, "EQUIPE");
    std::string nome;
    exigir(static_cast<bool>(entrada >> std::quoted(nome)) &&
           nome == equipe.getNome(), "nome da equipe nao confere");
    const std::size_t pilotos = lerQuantidade(entrada, 2);
    const std::size_t funcionarios = lerQuantidade(entrada, 1000);
    exigir(pilotos == 2, "cada equipe deve ter dois pilotos");

    // Substitui somente objetos da equipe temporaria. Nenhuma corrida
    // foi carregada nesse momento e nao existem ponteiros a invalidar.
    for (const Piloto* piloto : equipe.listarPilotos()) {
        const std::string id = piloto->getId();
        equipe.removerPiloto(id);
    }
    for (const Funcionario* funcionario : equipe.listarFuncionarios()) {
        const std::string id = funcionario->getId();
        equipe.removerFuncionario(id);
    }
    for (std::size_t i = 0; i < pilotos; ++i) {
        equipe.cadastrarPiloto(lerPiloto(entrada));
    }
    for (std::size_t i = 0; i < funcionarios; ++i) {
        equipe.cadastrarFuncionario(lerFuncionario(entrada));
    }
}

// ==========================================
// FINANCEIRO DA MERCEDES
// ==========================================

void Persistencia::escreverMercedes(
    std::ostream& saida, const EquipeControlavel& mercedes
) {
    const Financeiro& financeiro = mercedes.getFinanceiro();
    saida << "MERCEDES " << financeiro.getOrcamento() << ' '
          << financeiro.getSaldo() << ' '
          << financeiro.getReceitasTotais() << ' '
          << financeiro.getDespesasTotais() << ' '
          << financeiro.quantidadeTransacoes() << ' '
          << mercedes.competenciasPagas().size() << '\n';

    for (std::size_t i = 0; i < financeiro.quantidadeTransacoes(); ++i) {
        // A classe Transacao ainda possui getters nao const.
        Transacao t = financeiro.getTransacao(static_cast<int>(i));
        saida << "TRANSACAO " << t.getValor() << ' '
              << std::quoted(t.getData()) << ' '
              << std::quoted(t.getDescricao()) << '\n';
    }
    for (const std::string& competencia : mercedes.competenciasPagas()) {
        saida << "PAGA " << std::quoted(competencia) << '\n';
    }
}

void Persistencia::lerMercedes(
    std::istream& entrada, EquipeControlavel& mercedes
) {
    lerEtiqueta(entrada, "MERCEDES");
    double orcamento = 0.0, saldo = 0.0, receitas = 0.0, despesas = 0.0;
    exigir(static_cast<bool>(entrada >> orcamento >> saldo >> receitas >> despesas),
           "financeiro incompleto");
    const std::size_t transacoes = lerQuantidade(entrada, 100000);
    const std::size_t competencias = lerQuantidade(entrada, 2000);
    conferirNumero(orcamento, 0.0, 1e15);
    conferirNumero(saldo, 0.0, 1e15);
    conferirNumero(receitas, 0.0, 1e15);
    conferirNumero(despesas, 0.0, 1e15);

    // Reconstrucao pela API normal do financeiro, mantendo o registro
    // de transacoes e validando o saldo resultante.
    Financeiro refeito(orcamento);
    for (std::size_t i = 0; i < transacoes; ++i) {
        lerEtiqueta(entrada, "TRANSACAO");
        double valor = 0.0;
        std::string data, descricao;
        exigir(static_cast<bool>(entrada >> valor >> std::quoted(data)
               >> std::quoted(descricao)), "transacao incompleta");
        conferirNumero(valor, -1e15, 1e15);
        exigir(valor != 0.0 && !data.empty() && !descricao.empty(),
               "transacao invalida");
        if (valor > 0.0) {
            refeito.adicionarFundos(valor, data, descricao);
        } else {
            exigir(refeito.removerFundos(-valor, data, descricao),
                   "saldo insuficiente durante a reconstrucao");
        }
    }
    exigir(proximo(refeito.getSaldo(), saldo) &&
           proximo(refeito.getReceitasTotais(), receitas) &&
           proximo(refeito.getDespesasTotais(), despesas),
           "totais financeiros nao conferem com o extrato");

    std::set<std::string> pagas;
    for (std::size_t i = 0; i < competencias; ++i) {
        lerEtiqueta(entrada, "PAGA");
        std::string competencia;
        exigir(static_cast<bool>(entrada >> std::quoted(competencia)) &&
               pagas.insert(competencia).second,
               "competencia salarial duplicada");
    }
    mercedes.restaurarCompetenciasPagas(std::move(pagas));
    mercedes.getFinanceiro() = std::move(refeito);
}

// ==========================================
// RESULTADOS DE GPs
// ==========================================

void Persistencia::escreverCorrida(std::ostream& saida, const Corrida& corrida) {
    const int estado = corrida.getEstado() == EstadoCorrida::FINALIZADA ? 2 :
                       corrida.getEstado() == EstadoCorrida::NAO_INICIADA ? 0 : 1;
    if (estado == 1) {
        throw std::logic_error("Nao e possivel salvar GP em andamento.");
    }

    const auto& resultados = corrida.getResultados();
    saida << "CORRIDA " << std::quoted(corrida.getData()) << ' '
          << std::quoted(corrida.getCircuito().getNome()) << ' '
          << corrida.getClima() << ' ' << corrida.getQtdVoltas() << ' '
          << estado << ' ' << resultados.size() << '\n';
    for (const Resultado& r : resultados) {
        saida << "RESULTADO " << std::quoted(r.getPiloto().getId()) << ' '
              << r.getColocacao() << ' ' << r.getTempo() << ' '
              << r.getCompletouCorrida() << ' ' << r.getPontos() << ' '
              << r.getVoltasConcluidas() << ' ' << std::quoted(r.getOcorrencia())
              << ' ' << r.getDesclassificado() << '\n';
    }
}

void Persistencia::lerCorrida(
    std::istream& entrada, Corrida& corrida, Campeonato& campeonato
) {
    lerEtiqueta(entrada, "CORRIDA");
    std::string data, circuito;
    int clima = 0, voltas = 0, estado = -1;
    exigir(static_cast<bool>(entrada >> std::quoted(data) >> std::quoted(circuito)
           >> clima >> voltas >> estado), "cabecalho de GP incompleto");
    const std::size_t quantidade = lerQuantidade(entrada, 100);
    exigir(data == corrida.getData() &&
           circuito == corrida.getCircuito().getNome() &&
           clima == corrida.getClima() && voltas == corrida.getQtdVoltas(),
           "calendario diferente do programa");
    exigir(estado == 0 || estado == 2, "estado de GP invalido");
    exigir((estado == 0 && quantidade == 0) ||
           (estado == 2 && quantidade == campeonato.quantidadeEquipes() * 2),
           "numero de resultados invalido");

    if (estado == 0) {
        return;
    }

    for (std::size_t i = 0; i < campeonato.quantidadeEquipes(); ++i) {
        for (Piloto* piloto : campeonato.getEquipe(i).listarPilotos()) {
            corrida.adicionarPiloto(*piloto);
        }
    }

    std::vector<Resultado> resultados;
    resultados.reserve(quantidade);
    std::unordered_set<std::string> ids;
    for (std::size_t i = 0; i < quantidade; ++i) {
        lerEtiqueta(entrada, "RESULTADO");
        std::string id, ocorrencia;
        int posicao = 0, concluido = 0, pontos = 0, voltasConcluidas = 0, dsq = 0;
        double tempo = 0.0;
        exigir(static_cast<bool>(entrada >> std::quoted(id) >> posicao >> tempo
               >> concluido >> pontos >> voltasConcluidas >> std::quoted(ocorrencia)
               >> dsq), "resultado incompleto");
        exigir((concluido == 0 || concluido == 1) && (dsq == 0 || dsq == 1) &&
               posicao >= 0 && posicao <= static_cast<int>(quantidade) &&
               ids.insert(id).second, "resultado de piloto invalido");
        Piloto* piloto = buscarPiloto(campeonato, id);
        exigir(piloto != nullptr, "piloto nao cadastrado no GP");
        resultados.emplace_back(*piloto, posicao, tempo, concluido == 1,
                                pontos, voltasConcluidas, ocorrencia, dsq == 1);
    }
    corrida.restaurarResultados(std::move(resultados));
}

// ==========================================
// SIMULADOR
// ==========================================

void Persistencia::escreverSimulador(
    std::ostream& saida, const SimuladorDesempenho& simulador
) {
    simulador.salvarEstado(saida);
}

void Persistencia::lerSimulador(
    std::istream& entrada, SimuladorDesempenho& simulador,
    const Campeonato& campeonato
) {
    (void)campeonato;
    simulador.carregarEstado(entrada);
}

// ==========================================
// API PUBLICA
// ==========================================

void Persistencia::salvar(
    const Campeonato& campeonato,
    const SimuladorDesempenho& simulador,
    const std::string& caminho
) {
    if (caminho.empty()) {
        throw std::invalid_argument("Caminho de salvamento vazio.");
    }
    const fs::path destino(caminho);
    if (destino.has_parent_path()) {
        fs::create_directories(destino.parent_path());
    }
    const fs::path temporario = destino.string() + ".tmp";
    try {
        {
            std::ofstream arquivo(temporario, std::ios::trunc);
            if (!arquivo) {
                throw std::runtime_error("Nao foi possivel criar o salvamento.");
            }
            arquivo << std::setprecision(std::numeric_limits<double>::max_digits10);
            arquivo << "F1SAVE 2 " << campeonato.getTemporada() << ' '
                    << campeonato.getEtapaAtual() << ' '
                    << campeonato.quantidadeEquipes() << ' '
                    << campeonato.quantidadeEtapas() << '\n';
            for (std::size_t i = 0; i < campeonato.quantidadeEquipes(); ++i) {
                escreverEquipe(arquivo, campeonato.getEquipe(i));
            }
            escreverMercedes(arquivo, campeonato.getMercedes());
            for (std::size_t i = 0; i < campeonato.quantidadeEtapas(); ++i) {
                escreverCorrida(arquivo, campeonato.getCorrida(i));
            }
            escreverSimulador(arquivo, simulador);
            arquivo << "FIM\n";
            arquivo.flush();
            if (!arquivo) {
                throw std::runtime_error("Falha ao escrever o arquivo de salvamento.");
            }
        }
        std::error_code erro;
        fs::rename(temporario, destino, erro);
        if (erro) {
            fs::copy_file(temporario, destino, fs::copy_options::overwrite_existing);
            fs::remove(temporario);
        }
    } catch (...) {
        std::error_code ignorado;
        fs::remove(temporario, ignorado);
        throw;
    }
}

void Persistencia::carregar(
    Campeonato& campeonato,
    SimuladorDesempenho& simulador,
    const std::string& caminho
) {
    exigir(fs::exists(caminho), "arquivo nao encontrado");
    exigir(fs::file_size(caminho) <= 8u * 1024u * 1024u,
           "arquivo maior que o limite");
    std::ifstream arquivo(caminho);
    exigir(static_cast<bool>(arquivo), "nao foi possivel ler o arquivo");

    lerEtiqueta(arquivo, "F1SAVE");
    int versao = 0, temporada = 0;
    exigir(static_cast<bool>(arquivo >> versao >> temporada) && versao == 2,
           "versao de salvamento nao suportada");
    const std::size_t etapa = lerQuantidade(arquivo, 24);
    const std::size_t equipes = lerQuantidade(arquivo, 100);
    const std::size_t corridas = lerQuantidade(arquivo, 100);

    // A reconstrucao acontece isoladamente do campeonato atual.
    Campeonato recuperado(temporada);
    recuperado.carregarDadosPredefinidos();
    exigir(equipes == recuperado.quantidadeEquipes() &&
           corridas == recuperado.quantidadeEtapas() && etapa <= corridas,
           "estrutura do campeonato divergente");

    for (std::size_t i = 0; i < equipes; ++i) {
        lerEquipe(arquivo, recuperado.getEquipe(i));
    }
    lerMercedes(arquivo, recuperado.getMercedes());

    std::unordered_set<std::string> idsUnicos;
    for (std::size_t i = 0; i < equipes; ++i) {
        for (const Piloto* p : recuperado.getEquipe(i).listarPilotos()) {
            exigir(idsUnicos.insert(p->getId()).second, "ID de piloto duplicado");
        }
    }

    for (std::size_t i = 0; i < corridas; ++i) {
        Corrida& gp = recuperado.getCorridaMutavel(i);
        lerCorrida(arquivo, gp, recuperado);
        if (i < etapa) {
            exigir(gp.getEstado() == EstadoCorrida::FINALIZADA,
                   "GP passado nao foi concluido");
            recuperado.avancarEtapa();
        } else if (i > etapa) {
            exigir(gp.getEstado() == EstadoCorrida::NAO_INICIADA,
                   "GP futuro com resultado");
        }
    }

    // Os valores acumulados nos pilotos nao sao atualizados novamente.
    std::unordered_map<std::string, int> pontos;
    std::unordered_map<std::string, int> vitorias;
    for (std::size_t i = 0; i < corridas; ++i) {
        for (const Resultado& r : recuperado.getCorrida(i).getResultados()) {
            pontos[r.getPiloto().getId()] += r.getPontos();
            if (r.getColocacao() == 1 && r.getCompletouCorrida() &&
                !r.getDesclassificado()) {
                ++vitorias[r.getPiloto().getId()];
            }
        }
    }
    for (std::size_t i = 0; i < equipes; ++i) {
        for (const Piloto* p : recuperado.getEquipe(i).listarPilotos()) {
            exigir(p->getPontos() == pontos[p->getId()] &&
                   p->getVitorias() == vitorias[p->getId()],
                   "classificacao divergente dos resultados");
        }
    }

    SimuladorDesempenho simRecuperado(0);
    lerSimulador(arquivo, simRecuperado, recuperado);
    lerEtiqueta(arquivo, "FIM");
    std::string sobra;
    exigir(!(arquivo >> sobra), "conteudo adicional apos FIM");

    // Substitui ambos os estados somente apos validar todo o arquivo.
    campeonato = std::move(recuperado);
    simulador = std::move(simRecuperado);
}

std::vector<std::string> Persistencia::idsFuncionariosMercedes(
    const Campeonato& campeonato
) {
    std::vector<std::string> ids;
    for (const Funcionario* f : campeonato.getMercedes().listarFuncionarios()) {
        ids.push_back(f->getId());
    }
    return ids;
}
