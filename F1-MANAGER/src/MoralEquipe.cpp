
#include "MoralEquipe.hpp"

#include "Campeonato.hpp"
#include "funcionario.hpp"
#include "piloto.hpp"
#include "resultado.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

constexpr double CUSTO_REUNIAO = 125000.0;

std::string descricaoMoral(int valor) {
    if (valor >= 75) {
        return "Motivado";
    }

    if (valor >= 45) {
        return "Estavel";
    }

    return "Desmotivado";
}

void exigir(bool condicao, const std::string& motivo) {
    if (!condicao) {
        throw std::runtime_error(
            "Arquivo de moral invalido: " + motivo
        );
    }
}

} // namespace

int MoralEquipe::limitar(int valor) {
    return std::clamp(valor, 0, 100);
}

// ==========================================
// CONSTRUTOR E SINCRONIZACAO
// ==========================================

MoralEquipe::MoralEquipe(const Campeonato& campeonato) {
    sincronizar(campeonato);
}

void MoralEquipe::sincronizar(
    const Campeonato& campeonato
) {
    const EquipeControlavel& mercedes =
        campeonato.getMercedes();

    for (const Piloto* piloto : mercedes.listarPilotos()) {
        _pilotos.try_emplace(piloto->getId(), 65);
    }

    for (const Funcionario* funcionario :
         mercedes.listarFuncionarios()) {
        _funcionarios.try_emplace(funcionario->getId(), 70);
    }
}

// ==========================================
// ALTERACOES DA MORAL
// ==========================================

void MoralEquipe::alterarPiloto(
    const std::string& id,
    int variacao
) {
    const auto it = _pilotos.find(id);

    if (it != _pilotos.end()) {
        it->second = limitar(it->second + variacao);
    }
}

void MoralEquipe::alterarFuncionarios(int variacao) {
    for (auto& [id, moral] : _funcionarios) {
        (void)id;
        moral = limitar(moral + variacao);
    }
}

double MoralEquipe::mediaFuncionarios() const {
    if (_funcionarios.empty()) {
        return 50.0;
    }

    double soma = 0.0;

    for (const auto& [id, moral] : _funcionarios) {
        (void)id;
        soma += moral;
    }

    return soma / static_cast<double>(_funcionarios.size());
}

// ==========================================
// IMPACTO NO SIMULADOR
// ==========================================

double MoralEquipe::bonusSimulacao(
    const Piloto& piloto
) const {
    const auto it = _pilotos.find(piloto.getId());

    if (it == _pilotos.end()) {
        return 0.0;
    }

    const double bonusPiloto =
        (it->second - 50) * 0.03;

    const double bonusFuncionarios =
        (mediaFuncionarios() - 50.0) * 0.012;

    return std::clamp(
        bonusPiloto + bonusFuncionarios,
        -1.5,
        1.5
    );
}

// ==========================================
// EVENTOS DE GERENCIAMENTO
// ==========================================

void MoralEquipe::registrarMelhoria(
    const std::string& idPiloto
) {
    alterarPiloto(idPiloto, 3);
    alterarFuncionarios(1);
}

void MoralEquipe::registrarContratacao(
    const Campeonato& campeonato
) {
    sincronizar(campeonato);
    alterarFuncionarios(1);
}

void MoralEquipe::registrarPagamentoSalarios() {
    alterarFuncionarios(2);
}

// ==========================================
// RESULTADOS DAS CORRIDAS
// ==========================================

void MoralEquipe::registrarResultado(
    const Campeonato& campeonato,
    const Corrida& corrida
) {
    const int etapa =
        static_cast<int>(campeonato.getEtapaAtual());

    if (corrida.getEstado() != EstadoCorrida::FINALIZADA ||
        _ultimoGpRegistrado >= etapa) {
        return;
    }

    int pontosEquipe = 0;
    int podios = 0;
    int abandonos = 0;

    for (const Resultado& resultado :
         corrida.getResultados()) {

        const auto it =
            _pilotos.find(resultado.getPiloto().getId());

        if (it == _pilotos.end()) {
            continue;
        }

        int variacao = 0;

        if (resultado.getDesclassificado()) {
            variacao = -8;
            ++abandonos;
        }
        else if (!resultado.getCompletouCorrida()) {
            variacao = -6;
            ++abandonos;
        }
        else if (resultado.getColocacao() == 1) {
            variacao = 8;
            ++podios;
        }
        else if (resultado.getColocacao() <= 3) {
            variacao = 5;
            ++podios;
        }
        else if (resultado.getPontos() > 0) {
            variacao = 2;
        }
        else {
            variacao = -2;
        }

        alterarPiloto(it->first, variacao);

        pontosEquipe += resultado.getPontos();
    }

    if (podios > 0) {
        alterarFuncionarios(2);
    }
    else if (abandonos >= 2 || pontosEquipe == 0) {
        alterarFuncionarios(-2);
    }

    _ultimoGpRegistrado = etapa;
}

// ==========================================
// REUNIAO DE MOTIVACAO
// ==========================================

bool MoralEquipe::realizarReuniao(
    Campeonato& campeonato
) {
    const Corrida* atual =
        campeonato.getCorridaAtual();

    if (atual == nullptr ||
        atual->getEstado() != EstadoCorrida::NAO_INICIADA) {
        return false;
    }

    const int etapa =
        static_cast<int>(campeonato.getEtapaAtual());

    if (_ultimaReuniao == etapa) {
        return false;
    }

    const bool pagamento =
        campeonato.getMercedes().getFinanceiro().removerFundos(
            CUSTO_REUNIAO,
            atual->getData(),
            "Reuniao de motivacao da equipe"
        );

    if (!pagamento) {
        return false;
    }

    for (auto& [id, moral] : _pilotos) {
        (void)id;
        moral = limitar(moral + 3);
    }

    alterarFuncionarios(4);

    _ultimaReuniao = etapa;

    return true;
}

// ==========================================
// RELATORIO DE MORAL
// ==========================================

std::string MoralEquipe::relatorio(
    const Campeonato& campeonato
) const {
    std::ostringstream saida;

    saida << std::fixed << std::setprecision(2);

    saida << "===== MORAL DA MERCEDES =====\n";

    for (const Piloto* piloto :
         campeonato.getMercedes().listarPilotos()) {

        const auto it = _pilotos.find(piloto->getId());

        if (it == _pilotos.end()) {
            continue;
        }

        saida
            << piloto->getNome()
            << ": " << it->second << "/100 ("
            << descricaoMoral(it->second) << ")"
            << " | bonus teorico: "
            << bonusSimulacao(*piloto) << '\n';
    }

    saida << "Funcionarios:\n";

    const auto funcionarios =
        campeonato.getMercedes().listarFuncionarios();

    if (funcionarios.empty()) {
        saida << "  Nenhum funcionario contratado.\n";
    }

    for (const Funcionario* funcionario : funcionarios) {
        const auto it =
            _funcionarios.find(funcionario->getId());

        if (it == _funcionarios.end()) {
            continue;
        }

        saida
            << "  " << funcionario->getNome()
            << " (" << funcionario->getCargo() << ")"
            << ": " << it->second << "/100 ("
            << descricaoMoral(it->second) << ")\n";
    }

    saida
        << "Media dos funcionarios: "
        << mediaFuncionarios() << "/100\n"
        << "Reuniao de equipe: R$ "
        << CUSTO_REUNIAO
        << " (uma vez por etapa, antes do GP).\n"
        << "A moral ajusta o bonus estrategico "
        << "dentro dos limites do simulador.";

    saida << std::endl;

    return saida.str();
}

// ==========================================
// SALVAR MORAL
// ==========================================

void MoralEquipe::salvar(
    const Campeonato& campeonato,
    const std::string& caminho
) const {
    if (caminho.empty()) {
        throw std::invalid_argument(
            "Caminho da moral vazio."
        );
    }

    const std::filesystem::path destino(caminho);

    if (destino.has_parent_path()) {
        std::filesystem::create_directories(
            destino.parent_path()
        );
    }

    std::ofstream arquivo(destino, std::ios::trunc);

    if (!arquivo) {
        throw std::runtime_error(
            "Nao foi possivel criar o arquivo de moral."
        );
    }

    arquivo
        << "MORAL 1 "
        << campeonato.getTemporada() << ' '
        << campeonato.getEtapaAtual() << ' '
        << _ultimoGpRegistrado << ' '
        << _ultimaReuniao << '\n';

    arquivo << "PILOTOS " << _pilotos.size() << '\n';

    for (const auto& [id, moral] : _pilotos) {
        arquivo
            << std::quoted(id)
            << ' ' << moral << '\n';
    }

    arquivo
        << "FUNCIONARIOS "
        << _funcionarios.size() << '\n';

    for (const auto& [id, moral] : _funcionarios) {
        arquivo
            << std::quoted(id)
            << ' ' << moral << '\n';
    }

    arquivo << "FIM\n";
    arquivo.flush();

    if (!arquivo) {
        throw std::runtime_error(
            "Falha ao salvar a moral da equipe."
        );
    }
}

// ==========================================
// CARREGAR MORAL
// ==========================================

bool MoralEquipe::carregar(
    const Campeonato& campeonato,
    const std::string& caminho
) {
    if (caminho.empty()) {
        throw std::invalid_argument(
            "Caminho da moral vazio."
        );
    }

    std::ifstream arquivo(caminho);

    if (!arquivo) {
        if (std::filesystem::exists(caminho)) {
            throw std::runtime_error(
                "Nao foi possivel abrir o arquivo de moral."
            );
        }

        *this = MoralEquipe(campeonato);
        return false;
    }

    std::string campo;
    int versao = 0;
    int temporada = 0;
    std::size_t etapa = 0;
    int ultimoGP = -1;
    int ultimaReuniao = -1;

    if (!(arquivo >> campo >> versao
                  >> temporada >> etapa
                  >> ultimoGP >> ultimaReuniao) ||
        campo != "MORAL" ||
        versao != 1 ||
        temporada != campeonato.getTemporada() ||
        etapa != campeonato.getEtapaAtual() ||
        ultimoGP < -1 ||
        ultimaReuniao < -1 ||
        ultimoGP > static_cast<int>(etapa) ||
        ultimaReuniao > static_cast<int>(etapa)) {

        throw std::runtime_error(
            "Arquivo de moral pertence a outro estado da partida."
        );
    }

    MoralEquipe restaurada(campeonato);

    restaurada._ultimoGpRegistrado = ultimoGP;
    restaurada._ultimaReuniao = ultimaReuniao;

    auto carregarLista = [&arquivo](
        const std::string& nome,
        std::map<std::string, int>& destino
    ) {
        std::size_t quantidade = 0;
        std::string etiqueta;

        exigir(
            static_cast<bool>(
                arquivo >> etiqueta >> quantidade
            ) &&
            etiqueta == nome &&
            quantidade == destino.size(),
            nome
        );

        std::map<std::string, int> lidos;

        for (std::size_t i = 0; i < quantidade; ++i) {
            std::string id;
            int moral = -1;

            exigir(
                static_cast<bool>(
                    arquivo >> std::quoted(id) >> moral
                ) &&
                destino.count(id) == 1 &&
                moral >= 0 &&
                moral <= 100 &&
                lidos.emplace(id, moral).second,
                "registro de " + nome
            );
        }

        destino.swap(lidos);
    };

    carregarLista(
        "PILOTOS",
        restaurada._pilotos
    );

    carregarLista(
        "FUNCIONARIOS",
        restaurada._funcionarios
    );

    exigir(
        static_cast<bool>(arquivo >> campo) &&
        campo == "FIM",
        "fim"
    );

    exigir(
        !(arquivo >> campo),
        "conteudo extra"
    );

    *this = std::move(restaurada);

    return true;
}
