
#include "EvolucaoMercedes.hpp"

#include "Campeonato.hpp"
#include "piloto.hpp"
#include "resultado.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>

namespace {

void exigir(bool condicao, const std::string& erro) {
    if (!condicao) {
        throw std::runtime_error(
            "Historico de evolucao invalido: " + erro
        );
    }
}

bool valido(double valor, double min, double max) {
    return std::isfinite(valor) &&
           valor >= min && valor <= max;
}

// Confere se uma foto corresponde a um GP real do save.
void validarContraGP(
    const FotoGP& foto,
    const Campeonato& campeonato
) {
    exigir(
        foto.etapa < campeonato.quantidadeEtapas(),
        "indice do GP"
    );

    const Corrida& gp = campeonato.getCorrida(foto.etapa);

    exigir(
        gp.getEstado() == EstadoCorrida::FINALIZADA,
        "GP nao finalizado"
    );

    exigir(
        foto.data == gp.getData() &&
        foto.circuito == gp.getCircuito().getNome(),
        "identificacao do GP"
    );

    exigir(
        valido(foto.saldo, 0.0, 1e15),
        "saldo"
    );

    exigir(
        foto.carros.size() ==
        campeonato.getMercedes().listarPilotos().size(),
        "quantidade de carros"
    );

    std::unordered_set<std::string> ids;

    for (const FotoCarro& carro : foto.carros) {
        exigir(
            ids.insert(carro.id).second &&
            !carro.nome.empty(),
            "ID repetido"
        );

        const Piloto* p =
            campeonato.getMercedes().buscarPiloto(carro.id);

        exigir(
            p != nullptr && p->getNome() == carro.nome,
            "piloto desconhecido"
        );

        bool resultadoOk = false;

        for (const Resultado& r : gp.getResultados()) {
            if (r.getPiloto().getId() == carro.id) {
                resultadoOk =
                    r.getColocacao() == carro.colocacao &&
                    r.getPontos() == carro.pontos;
                break;
            }
        }

        exigir(
            resultadoOk,
            "resultado nao corresponde ao save"
        );

        exigir(
            valido(carro.desempenho, 0.0, 100.0) &&
            valido(carro.condicao, 0.0, 100.0) &&
            valido(carro.motor, 0.0, 100.0) &&
            valido(carro.freio, 0.0, 100.0) &&
            valido(carro.suspensao, 0.0, 100.0) &&
            valido(carro.chassi, 0.0, 100.0),
            "indicador de carro"
        );
    }
}

} // namespace

// ==========================================
// REGISTRAR A EVOLUCAO APOS UM GP
// ==========================================

bool EvolucaoMercedes::registrar(
    const Campeonato& campeonato
) {
    const std::size_t etapa = campeonato.getEtapaAtual();

    if (etapa >= campeonato.quantidadeEtapas()) {
        return false;
    }

    const Corrida& gp = campeonato.getCorrida(etapa);

    if (gp.getEstado() != EstadoCorrida::FINALIZADA) {
        return false;
    }

    if (!_historico.empty()) {
        if (etapa == _historico.back().etapa) {
            return false;
        }

        if (etapa < _historico.back().etapa) {
            throw std::logic_error(
                "Historico adiantado em relacao ao campeonato."
            );
        }
    }

    FotoGP foto;

    foto.etapa = etapa;
    foto.data = gp.getData();
    foto.circuito = gp.getCircuito().getNome();

    foto.saldo =
        campeonato.getMercedes().getFinanceiro().getSaldo();

    for (
        const Piloto* p :
        campeonato.getMercedes().listarPilotos()
    ) {
        const auto it = std::find_if(
            gp.getResultados().begin(),
            gp.getResultados().end(),

            [p](const Resultado& r) {
                return r.getPiloto().getId() == p->getId();
            }
        );

        if (it == gp.getResultados().end()) {
            throw std::logic_error(
                "GP sem resultado de piloto Mercedes."
            );
        }

        const Carro& c = p->getCarro();

        foto.carros.push_back({
            p->getId(),
            p->getNome(),
            it->getColocacao(),
            it->getPontos(),
            c.calcularDesempenho(),
            c.getCondicao(),
            c.qualidadeMotor(),
            c.qualidadeFreio(),
            c.qualidadeSuspensao(),
            c.qualidadeChassi()
        });
    }

    validarContraGP(foto, campeonato);

    _historico.push_back(std::move(foto));

    return true;
}

std::size_t EvolucaoMercedes::quantidade() const {
    return _historico.size();
}

// ==========================================
// RELATORIO DA EVOLUCAO
// ==========================================

std::string EvolucaoMercedes::relatorio() const {
    std::ostringstream out;

    out << std::fixed << std::setprecision(2);

    out << "===== EVOLUCAO MERCEDES POR GP =====\n";

    if (_historico.empty()) {
        out << "Nenhum snapshot registrado. "
            << "Simule um GP para comecar.\n";

        return out.str();
    }

    for (const FotoGP& gp : _historico) {
        out << "GP " << gp.etapa + 1
            << " - " << gp.circuito
            << " (" << gp.data << ")"
            << " | Saldo: " << gp.saldo << '\n';

        for (const FotoCarro& atual : gp.carros) {
            out << "  " << atual.nome
                << " P" << atual.colocacao
                << " (" << atual.pontos << " pts)"
                << " | Forca: " << atual.desempenho
                << " | Condicao: " << atual.condicao
                << "%\n"

                << "    Motor " << atual.motor
                << " / Freio " << atual.freio
                << " / Suspensao " << atual.suspensao
                << " / Chassi " << atual.chassi;

            // Procura a foto anterior do mesmo piloto.
            for (
                auto anterior = _historico.rbegin();
                anterior != _historico.rend();
                ++anterior
            ) {
                if (anterior->etapa >= gp.etapa) {
                    continue;
                }

                const auto it = std::find_if(
                    anterior->carros.begin(),
                    anterior->carros.end(),

                    [&atual](const FotoCarro& c) {
                        return c.id == atual.id;
                    }
                );

                if (it != anterior->carros.end()) {
                    out
                        << " | Variacao de forca desde ultimo registro: "
                        << std::showpos
                        << (atual.desempenho - it->desempenho)
                        << std::noshowpos;

                    break;
                }
            }

            out << std::endl;
        }
    }

    out << "Valores capturados apos cada GP, "
        << "sem reconstruir dados passados.\n";

    return out.str();
}

// ==========================================
// SALVAR O HISTORICO
// ==========================================

void EvolucaoMercedes::salvar(
    const Campeonato& campeonato,
    const std::string& caminho
) const {
    if (caminho.empty()) {
        throw std::invalid_argument("Caminho vazio.");
    }

    // Valida os registros antes de alterar o arquivo.
    for (const FotoGP& gp : _historico) {
        validarContraGP(gp, campeonato);
    }

    const std::filesystem::path destino(caminho);

    if (destino.has_parent_path()) {
        std::filesystem::create_directories(
            destino.parent_path()
        );
    }

    std::ofstream arquivo(
        destino,
        std::ios::trunc
    );

    if (!arquivo) {
        throw std::runtime_error(
            "Falha ao criar historico de evolucao."
        );
    }

    arquivo << std::setprecision(17)
            << "EVOLUCAO 1 "
            << campeonato.getTemporada()
            << ' ' << _historico.size() << '\n';

    for (const FotoGP& gp : _historico) {
        arquivo
            << "GP "
            << gp.etapa << ' '
            << std::quoted(gp.data) << ' '
            << std::quoted(gp.circuito) << ' '
            << gp.saldo << ' '
            << gp.carros.size() << '\n';

        for (const FotoCarro& c : gp.carros) {
            arquivo
                << "CARRO "
                << std::quoted(c.id) << ' '
                << std::quoted(c.nome) << ' '
                << c.colocacao << ' '
                << c.pontos << ' '
                << c.desempenho << ' '
                << c.condicao << ' '
                << c.motor << ' '
                << c.freio << ' '
                << c.suspensao << ' '
                << c.chassi << '\n';
        }
    }

    arquivo << "FIM\n";
    arquivo.flush();

    if (!arquivo) {
        throw std::runtime_error(
            "Falha ao gravar historico de evolucao."
        );
    }
}

// ==========================================
// CARREGAR O HISTORICO
// ==========================================

bool EvolucaoMercedes::carregar(
    const Campeonato& campeonato,
    const std::string& caminho
) {
    if (caminho.empty()) {
        throw std::invalid_argument("Caminho vazio.");
    }

    std::ifstream arquivo(caminho);

    if (!arquivo) {
        if (std::filesystem::exists(caminho)) {
            throw std::runtime_error(
                "Falha ao abrir historico de evolucao."
            );
        }

        _historico.clear();
        return false;
    }

    std::string etiqueta;
    int versao = 0;
    int temporada = 0;
    std::size_t n = 0;

    exigir(
        static_cast<bool>(
            arquivo >> etiqueta
                    >> versao
                    >> temporada
                    >> n
        ) &&
        etiqueta == "EVOLUCAO" &&
        versao == 1 &&
        temporada == campeonato.getTemporada() &&
        n <= campeonato.quantidadeEtapas(),
        "cabecalho"
    );

    std::vector<FotoGP> lidos;
    lidos.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        FotoGP gp;
        std::size_t carros = 0;

        exigir(
            static_cast<bool>(
                arquivo >> etiqueta
                        >> gp.etapa
                        >> std::quoted(gp.data)
                        >> std::quoted(gp.circuito)
                        >> gp.saldo
                        >> carros
            ) &&
            etiqueta == "GP" &&
            carros == 2,
            "registro GP"
        );

        if (!lidos.empty()) {
            exigir(
                gp.etapa > lidos.back().etapa,
                "ordem dos GPs"
            );
        }

        for (std::size_t j = 0; j < carros; ++j) {
            FotoCarro c;

            exigir(
                static_cast<bool>(
                    arquivo >> etiqueta
                            >> std::quoted(c.id)
                            >> std::quoted(c.nome)
                            >> c.colocacao
                            >> c.pontos
                            >> c.desempenho
                            >> c.condicao
                            >> c.motor
                            >> c.freio
                            >> c.suspensao
                            >> c.chassi
                ) &&
                etiqueta == "CARRO",
                "registro carro"
            );

            gp.carros.push_back(std::move(c));
        }

        validarContraGP(gp, campeonato);

        lidos.push_back(std::move(gp));
    }

    exigir(
        static_cast<bool>(arquivo >> etiqueta) &&
        etiqueta == "FIM",
        "fim do arquivo"
    );

    exigir(
        !(arquivo >> etiqueta),
        "dados extras"
    );

    _historico.swap(lidos);

    return true;
}
