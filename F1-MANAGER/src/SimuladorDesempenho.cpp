
#include "SimuladorDesempenho.hpp"
#include "resultado.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <iosfwd>
#include <cctype>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

// Representa o estado temporario de um piloto na pista.
// Os dados sao usados durante a simulacao de um GP.
struct PilotoNaPista {
    Piloto* piloto;

    // Trabalhamos com uma copia do carro.
    // Assim o combustivel do carro cadastrado nao e alterado.
    Carro carro;

    double tempo = 0.0;
    int voltas = 0;
    bool ativo = true;

    std::string ocorrencia = "Finalizou";
    EstrategiaPneus estrategia;
    CompostoPneu pneu;
    double desgastePneu = 0.0;
    int paradas = 0;
    int paradasLentas = 0;
    int paradasClimaticas = 0;
    int errosPista = 0;
    bool paradaProgramadaFeita = false;

    PilotoNaPista(Piloto& p, const EstrategiaPneus& plano)
        : piloto(&p),
          carro(p.getCarro()),
          estrategia(plano),
          pneu(plano.inicial) {}
};

// Estatisticas acumuladas com maior peso para anos recentes.
struct AcumuladoHistorico {
    double totalPonderado = 0.0;
    double pesoTotal = 0.0;
    int resultados = 0;

    void adicionar(double valor, double peso) {
        totalPonderado += valor * peso;
        pesoTotal += peso;
        ++resultados;
    }

    double media() const {
        return pesoTotal > 0.0 ? totalPonderado / pesoTotal : 0.0;
    }
};

// Compatibiliza o modelo do carro de 2026 com o ID da base historica.
std::string idEquipe(const std::string& modelo) {
    std::string id;
    for (unsigned char caractere : modelo) {
        if (std::isalpha(caractere)) {
            id += static_cast<char>(std::tolower(caractere));
        }
    }

    if (id == "astonmartin") {
        return "aston";
    }

    return id;
}

std::string chaveEquipeGp(const ResultadoHistorico& resultado) {
    return std::to_string(resultado.ano) + ":" +
           resultado.gpId + ":" + resultado.equipeId;
}

bool compostoValido(CompostoPneu composto) {
    switch (composto) {
        case CompostoPneu::MACIO:
        case CompostoPneu::MEDIO:
        case CompostoPneu::DURO:
        case CompostoPneu::INTERMEDIARIO:
        case CompostoPneu::CHUVA:
            return true;
    }
    return false;
}

bool pneuSeco(CompostoPneu composto) {
    return composto == CompostoPneu::MACIO ||
           composto == CompostoPneu::MEDIO ||
           composto == CompostoPneu::DURO;
}

EstrategiaPneus estrategiaAutomatica(
    int voltas,
    Clima clima,
    const Piloto& piloto
) {
    EstrategiaPneus plano;

    if (clima == Clima::CHUVA) {
        // Pista molhada nao exige troca obrigatoria de composto.
        plano.inicial = CompostoPneu::CHUVA;
        plano.depois = CompostoPneu::CHUVA;
        plano.voltaParada = voltas > 24 ? voltas / 2 : 0;
    }
    else if (voltas >= 8 && piloto.getConsistencia() >= 90.0) {
        // Pilotos consistentes podem arriscar pneus mais rapidos.
        plano.inicial = CompostoPneu::MACIO;
        plano.depois = CompostoPneu::MEDIO;
        plano.voltaParada = std::max(1, voltas * 2 / 5);
    }
    else {
        // Plano conservador, usado automaticamente quando necessario.
        plano.voltaParada = voltas >= 2 ? voltas / 2 : 0;
    }

    return plano;
}

void validarEstrategia(
    const EstrategiaPneus& plano,
    int voltas,
    Clima clima
) {
    if (!compostoValido(plano.inicial) ||
        !compostoValido(plano.depois) ||
        plano.voltaParada < 0 ||
        plano.voltaParada >= voltas) {
        throw std::invalid_argument("Estrategia de pneus invalida.");
    }

    // Regra simplificada: em pista seca, usar dois compostos secos
    // diferentes nas corridas com mais de uma volta.
    if (clima != Clima::CHUVA && voltas >= 2 &&
        (plano.voltaParada == 0 ||
         !pneuSeco(plano.inicial) ||
         !pneuSeco(plano.depois) ||
         plano.inicial == plano.depois)) {
        throw std::invalid_argument(
            "Em pista seca, planeje uma parada com dois pneus secos diferentes."
        );
    }
}

double fatorAderencia(CompostoPneu pneu, Clima clima) {
    if (clima == Clima::CHUVA) {
        switch (pneu) {
            case CompostoPneu::CHUVA: return 1.0;
            case CompostoPneu::INTERMEDIARIO: return 1.035;
            case CompostoPneu::MACIO: return 1.31;
            case CompostoPneu::MEDIO: return 1.34;
            case CompostoPneu::DURO: return 1.37;
        }
    }

    switch (pneu) {
        case CompostoPneu::MACIO: return 0.982;
        case CompostoPneu::MEDIO: return 1.0;
        case CompostoPneu::DURO: return 1.014;
        case CompostoPneu::INTERMEDIARIO: return 1.14;
        case CompostoPneu::CHUVA: return 1.23;
    }

    throw std::logic_error("Composto de pneu desconhecido.");
}

double desgastePorVolta(
    CompostoPneu pneu,
    Clima clima,
    Circuito& pista
) {
    double base = 0.0;
    switch (pneu) {
        case CompostoPneu::MACIO: base = 7.5; break;
        case CompostoPneu::MEDIO: base = 5.0; break;
        case CompostoPneu::DURO: base = 3.6; break;
        case CompostoPneu::INTERMEDIARIO: base = 5.0; break;
        case CompostoPneu::CHUVA: base = 3.8; break;
    }

    // Pistas longas ou sinuosas exigem mais dos pneus.
    const double fatorPista = std::clamp(
        0.75 + pista.getExtensao() / 25.0 +
        static_cast<double>(pista.getCurvas()) / 250.0,
        0.75, 1.35
    );

    const bool inadequado =
        (clima == Clima::CHUVA && pneuSeco(pneu)) ||
        (clima != Clima::CHUVA && !pneuSeco(pneu));

    return base * fatorPista * (inadequado ? 1.5 : 1.0);
}

double fatorDesgaste(double desgaste) {
    return 1.0 + 0.0003 * desgaste +
           0.0012 * std::max(0.0, desgaste - 50.0);
}

// Tempo perdido no box durante a troca. Valor didatico simplificado.
double tempoPitStop(Circuito& pista) {
    return 20.0 + 0.8 * pista.getExtensao();
}

// Uma parada sob Safety Car custa menos tempo relativo aos carros na pista.
// A equipe pode ocasionalmente perder segundos extras durante a troca.
void trocarPneus(
    PilotoNaPista& estado,
    CompostoPneu proximo,
    Circuito& pista,
    std::mt19937& gerador,
    bool safetyCar,
    bool eventosAtivos
) {
    double duracao = tempoPitStop(pista) * (safetyCar ? 0.65 : 1.0);

    if (eventosAtivos) {
        std::uniform_real_distribution<double> sorteio(0.0, 1.0);
        std::normal_distribution<double> oscilacao(0.0, 0.75);
        duracao += std::max(-1.5, oscilacao(gerador));

        if (sorteio(gerador) < 0.035) {
            duracao += 3.0 + 5.0 * sorteio(gerador);
            ++estado.paradasLentas;
        }
    }

    estado.pneu = proximo;
    estado.desgastePneu = 0.0;
    estado.tempo += std::max(1.0, duracao);
    ++estado.paradas;
}

// Transicoes graduais evitam saltos instantaneos de sol para chuva intensa.
// O clima inicial permanece a referencia do calendario; a mudanca e local ao GP.
bool atualizarClima(Clima& clima, std::mt19937& gerador, bool eventosAtivos) {
    if (!eventosAtivos) {
        return false;
    }

    std::uniform_real_distribution<double> sorteio(0.0, 1.0);
    if (sorteio(gerador) >= 0.025) {
        return false;
    }

    if (clima == Clima::SOL) {
        clima = Clima::NUBLADO;
    } else if (clima == Clima::CHUVA) {
        clima = Clima::NUBLADO;
    } else {
        clima = sorteio(gerador) < 0.5 ? Clima::SOL : Clima::CHUVA;
    }
    return true;
}

} // namespace

const char* nomeCompostoPneu(CompostoPneu composto) {
    switch (composto) {
        case CompostoPneu::MACIO: return "Macio";
        case CompostoPneu::MEDIO: return "Medio";
        case CompostoPneu::DURO: return "Duro";
        case CompostoPneu::INTERMEDIARIO: return "Intermediario";
        case CompostoPneu::CHUVA: return "Chuva";
    }
    return "Desconhecido";
}

// ========================================
// CONSTRUTOR
// ========================================

SimuladorDesempenho::SimuladorDesempenho(
    std::uint32_t semente,
    ConfiguracaoSimulacao config
)
    : _gerador(semente),
      _config(config) {

    // Validacao das configuracoes de simulacao.
    if (!std::isfinite(_config.variacaoVolta) ||
        _config.variacaoVolta < 0.0 ||
        _config.variacaoVolta > 0.5 ||

        !std::isfinite(_config.probabilidadeFalhaBase) ||
        _config.probabilidadeFalhaBase < 0.0 ||
        _config.probabilidadeFalhaBase > 1.0 ||

        !std::isfinite(_config.consumoPorKm) ||
        _config.consumoPorKm < 0.0) {

        throw std::invalid_argument(
            "Configuracao de simulacao invalida."
        );
    }
}

// ========================================
// AJUSTES DO HISTORICO
// ========================================

void SimuladorDesempenho::configurarHistorico(
    const BancoHistoricoF1& historico
) {
    std::unordered_map<std::string, AcumuladoHistorico> equipes;
    std::unordered_map<std::string, AcumuladoHistorico> pilotos;
    std::unordered_map<std::string, std::pair<double, int>> equipesPorGp;

    // Primeiro calcula a pontuacao media de cada equipe em cada GP.
    // O mesmo carro e usado por dois pilotos nessa comparacao.
    for (const ResultadoHistorico& r : historico.resultados()) {
        if (r.ano < 2022 || r.ano > 2025) {
            continue;
        }

        const double peso = static_cast<double>(r.ano - 2021);
        equipes[r.equipeId].adicionar(r.pontos, peso);
        auto& gp = equipesPorGp[chaveEquipeGp(r)];
        gp.first += r.pontos;
        ++gp.second;
    }

    // A vantagem individual e comparada com a media dos colegas
    // da mesma equipe, para reduzir a influencia do carro.
    for (const ResultadoHistorico& r : historico.resultados()) {
        if (r.ano < 2022 || r.ano > 2025) {
            continue;
        }

        const auto& gp = equipesPorGp.at(chaveEquipeGp(r));
        const double mediaEquipe = gp.first / gp.second;
        const double diferenca = std::clamp(
            r.pontos - mediaEquipe, -12.0, 12.0
        );

        pilotos[r.pilotoId].adicionar(
            diferenca, static_cast<double>(r.ano - 2021)
        );
    }

    std::unordered_map<std::string, double> novosPilotos;
    std::unordered_map<std::string, double> novasEquipes;

    // Cinco resultados evitam transformar um unico GP em uma nota.
    for (const auto& [id, dados] : pilotos) {
        if (dados.resultados >= 5) {
            novosPilotos[id] = std::clamp(
                dados.media() * 0.20, -1.5, 1.5
            );
        }
    }

    for (const auto& [id, dados] : equipes) {
        if (dados.resultados >= 5) {
            novasEquipes[id] = std::clamp(
                (dados.media() - 6.0) * 0.15, -1.5, 1.5
            );
        }
    }

    _ajustesPilotos.swap(novosPilotos);
    _ajustesEquipes.swap(novasEquipes);
}

// ========================================
// PLANEJAMENTO DE PNEUS
// ========================================

void SimuladorDesempenho::definirEstrategia(
    const std::string& idPiloto,
    const EstrategiaPneus& estrategia
) {
    if (idPiloto.empty() ||
        !compostoValido(estrategia.inicial) ||
        !compostoValido(estrategia.depois) ||
        estrategia.voltaParada < 0) {
        throw std::invalid_argument("Plano de pneus invalido.");
    }

    _estrategiasPilotos[idPiloto] = estrategia;
}

void SimuladorDesempenho::limparEstrategias() {
    _estrategiasPilotos.clear();
}

// ========================================
// CALCULO DO DESEMPENHO
// ========================================

double SimuladorDesempenho::calcularDesempenho(
    const Piloto& piloto,
    const Carro& carro,
    Clima clima
) const {

    // Em condicoes de chuva, a habilidade do piloto
    // possui maior influencia no desempenho.
    //
    // A consistencia sera utilizada na variacao
    // dos tempos entre as voltas.

    const double pesoPiloto =
        (clima == Clima::CHUVA) ? 0.55 : 0.40;

    double bonusPiloto = 0.0;
    const auto resultadoPiloto = _ajustesPilotos.find(piloto.getId());
    if (resultadoPiloto != _ajustesPilotos.end()) {
        bonusPiloto = resultadoPiloto->second;
    }

    double bonusEquipe = 0.0;
    const auto resultadoEquipe = _ajustesEquipes.find(
        idEquipe(carro.getModelo())
    );
    if (resultadoEquipe != _ajustesEquipes.end()) {
        bonusEquipe = resultadoEquipe->second;
    }

    const double habilidade = std::clamp(
        piloto.getHabilidade() + bonusPiloto, 0.0, 100.0
    );
    const double qualidade = std::clamp(
        carro.calcularDesempenho() + bonusEquipe, 0.0, 100.0
    );

    const double indice =
        pesoPiloto * habilidade +
        (1.0 - pesoPiloto) * qualidade;

    return std::clamp(indice, 0.0, 100.0);
}

// ========================================
// SIMULACAO DE CORRIDA
// ========================================

void SimuladorDesempenho::simularCorrida(
    Corrida& corrida,
    const std::unordered_map<const Piloto*, double>& bonusPorPiloto
) {

    // Uma corrida finalizada nao pode ser simulada novamente.
    if (corrida.getEstado() != EstadoCorrida::NAO_INICIADA) {
        throw std::logic_error(
            "Esta corrida ja foi iniciada ou finalizada."
        );
    }

    if (corrida.getPilotos().size() < 2) {
        throw std::logic_error(
            "A corrida exige pelo menos dois pilotos."
        );
    }

    // Garante que os bonus pertencem a pilotos inscritos e respeitam o limite.
    for (const auto& entrada : bonusPorPiloto) {
        const bool inscrito = std::find(
            corrida.getPilotos().begin(),
            corrida.getPilotos().end(),
            entrada.first
        ) != corrida.getPilotos().end();

        if (!inscrito ||
            !std::isfinite(entrada.second) ||
            entrada.second < 0.0 ||
            entrada.second > 3.0) {

            throw std::invalid_argument(
                "Bonus estrategico invalido."
            );
        }
    }

    // Impede aplicar planos antigos a pilotos nao inscritos neste GP.
    for (const auto& [id, plano] : _estrategiasPilotos) {
        const bool inscrito = std::any_of(
            corrida.getPilotos().begin(),
            corrida.getPilotos().end(),
            [&id](const Piloto* piloto) {
                return piloto != nullptr && piloto->getId() == id;
            }
        );

        if (!inscrito) {
            throw std::invalid_argument(
                "Estrategia cadastrada para piloto nao inscrito."
            );
        }
    }

    // ========================================
    // DADOS DO CIRCUITO
    // ========================================

    Circuito pista = corrida.getCircuito();

    const double extensaoKm = pista.getExtensao();
    const int curvas = pista.getCurvas();

    if (!std::isfinite(extensaoKm) ||
        extensaoKm <= 0.0 ||
        curvas < 0) {

        throw std::invalid_argument(
            "Dados de circuito invalidos."
        );
    }

    const Clima climaInicial = converterClima(corrida.getClima());
    Clima clima = climaInicial;

    // O modo deterministico dos testes desativa eventos adicionais.
    const bool eventosAtivos = _config.variacaoVolta > 0.0;
    int voltasSafetyCar = 0;
    int totalSafetyCar = 0;
    int mudancasClima = 0;

    // Velocidade media teorica de referencia.
    // Mais curvas reduzem a velocidade media.
    const double velocidadeBase = std::clamp(
        245.0 - 0.7 * static_cast<double>(curvas),
        130.0,
        245.0
    );

    // Converte distancia/velocidade para segundos.
    const double tempoBaseSeg =
        extensaoKm * 3600.0 / velocidadeBase;

    // O consumo e o ritmo passam a depender do clima de cada volta.
    // O Safety Car reduz consumo e desgaste, mas tambem diminui o ritmo.

    // ========================================
    // PREPARACAO DOS PILOTOS
    // ========================================

    std::vector<PilotoNaPista> participantes;

    participantes.reserve(
        corrida.getPilotos().size()
    );

    for (Piloto* piloto : corrida.getPilotos()) {
        if (piloto == nullptr) {
            throw std::logic_error(
                "Piloto nulo na corrida."
            );
        }

        const auto encontrada = _estrategiasPilotos.find(piloto->getId());
        const EstrategiaPneus plano =
            encontrada != _estrategiasPilotos.end()
                ? encontrada->second
                : estrategiaAutomatica(
                    corrida.getQtdVoltas(), climaInicial, *piloto
                );

        validarEstrategia(plano, corrida.getQtdVoltas(), climaInicial);
        participantes.emplace_back(*piloto, plano);
    }

    // ========================================
    // DISTRIBUICOES ALEATORIAS
    // ========================================

    // CORRECAO:
    // A distribuicao normal exige desvio padrao > 0.
    //
    // Utilizamos desvio padrao 1 e multiplicamos
    // o resultado por _config.variacaoVolta.
    //
    // Dessa forma, configuracoes com variacaoVolta = 0
    // tambem funcionam corretamente.
    std::normal_distribution<double> variacao(
        0.0,
        1.0
    );

    // Distribuicao uniforme para verificar falhas.
    std::uniform_real_distribution<double> sorteio(
        0.0,
        1.0
    );

    // ========================================
    // SIMULACAO VOLTA A VOLTA
    // ========================================

    for (int volta = 0; volta < corrida.getQtdVoltas(); ++volta) {
        const bool mudouClima = atualizarClima(clima, _gerador, eventosAtivos);
        if (mudouClima) {
            ++mudancasClima;
        }

        const bool safetyCar = voltasSafetyCar > 0;
        bool incidenteNestaVolta = false;

        if (safetyCar) {
            ++totalSafetyCar;
        }

        const double fatorClima =
            clima == Clima::CHUVA ? 1.12 :
            clima == Clima::NUBLADO ? 1.025 : 1.0;

        const double consumoPorVolta =
            extensaoKm * _config.consumoPorKm *
            (clima == Clima::CHUVA ? 1.03 : 1.0) *
            (safetyCar ? 0.75 : 1.0);

        for (PilotoNaPista& estado : participantes) {
            if (!estado.ativo) {
                continue;
            }

            // Se o tempo mudou, a equipe ajusta os pneus antes da volta.
            // A parada automatica so ocorre apos uma mudanca real de clima.
            if (mudouClima) {
                const bool inadequado =
                    clima == Clima::CHUVA
                        ? pneuSeco(estado.pneu)
                        : !pneuSeco(estado.pneu);

                if (inadequado) {
                    const CompostoPneu adequado =
                        clima == Clima::CHUVA
                            ? CompostoPneu::CHUVA
                            : CompostoPneu::MEDIO;
                    trocarPneus(estado, adequado, pista, _gerador,
                                safetyCar, eventosAtivos);
                    ++estado.paradasClimaticas;

                    // Evita que um plano antigo instale pneus inadequados.
                    estado.paradaProgramadaFeita = true;
                }
            }

            if (!estado.paradaProgramadaFeita &&
                estado.estrategia.voltaParada > 0 &&
                estado.voltas == estado.estrategia.voltaParada) {
                trocarPneus(estado, estado.estrategia.depois, pista,
                            _gerador, safetyCar, eventosAtivos);
                estado.paradaProgramadaFeita = true;
            }

            if (estado.desgastePneu >= 90.0) {
                const CompostoPneu seguro =
                    clima == Clima::CHUVA
                        ? CompostoPneu::CHUVA
                        : CompostoPneu::DURO;
                trocarPneus(estado, seguro, pista, _gerador,
                            safetyCar, eventosAtivos);
            }

            const double qualidade = estado.carro.calcularDesempenho();
            const double chanceFalha = std::clamp(
                _config.probabilidadeFalhaBase +
                (100.0 - qualidade) * 0.000015 +
                (clima == Clima::CHUVA ? 0.0005 : 0.0),
                0.0, 1.0
            );

            if (sorteio(_gerador) < chanceFalha) {
                estado.ativo = false;
                estado.ocorrencia = "Falha mecanica";
                // Algumas falhas exigem neutralizacao da prova.
                if (eventosAtivos && sorteio(_gerador) < 0.35) {
                    incidenteNestaVolta = true;
                }
                continue;
            }

            // Incidentes tornam-se mais provaveis na chuva e com pneus gastos.
            if (eventosAtivos && !safetyCar) {
                const double chanceIncidente = std::clamp(
                    0.00020 +
                    (100.0 - estado.piloto->getConsistencia()) * 0.000018 +
                    (clima == Clima::CHUVA ? 0.00065 : 0.0) +
                    (estado.desgastePneu >= 80.0 ? 0.00060 : 0.0),
                    0.0, 0.02
                );
                if (sorteio(_gerador) < chanceIncidente) {
                    estado.ativo = false;
                    estado.ocorrencia = "Incidente de pista";
                    incidenteNestaVolta = true;
                    continue;
                }
            }

            if (!estado.carro.consumirCombustivel(consumoPorVolta)) {
                estado.ativo = false;
                estado.ocorrencia = "Combustivel insuficiente";
                continue;
            }

            const auto itBonus = bonusPorPiloto.find(estado.piloto);
            const double bonus = itBonus == bonusPorPiloto.end()
                ? 0.0 : itBonus->second;
            const double indice = std::clamp(
                calcularDesempenho(*estado.piloto, estado.carro, clima) + bonus,
                0.0, 100.0
            );

            const double fatorRitmo = 1.0 + (100.0 - indice) * 0.0014;

            double ruido = 0.0;
            if (_config.variacaoVolta > 0.0) {
                ruido = variacao(_gerador) * _config.variacaoVolta *
                    (1.0 + (100.0 - estado.piloto->getConsistencia()) / 150.0);
            }
            const double fatorVariacao = std::clamp(1.0 + ruido, 0.80, 1.20);
            const double fatorPeso = 1.0 + std::clamp(
                estado.carro.getCombustivel() * 0.00025, 0.0, 0.04
            );

            const double tempoVolta = tempoBaseSeg * fatorClima *
                fatorRitmo * fatorVariacao * fatorPeso *
                fatorAderencia(estado.pneu, clima) *
                fatorDesgaste(estado.desgastePneu) *
                (safetyCar ? 1.30 : 1.0);

            estado.tempo += tempoVolta;
            ++estado.voltas;

            // Pequenas escapadas provocam perda de tempo sem abandono.
            if (eventosAtivos && !safetyCar) {
                const double chanceErro = std::clamp(
                    0.0015 +
                    (100.0 - estado.piloto->getConsistencia()) * 0.00005 +
                    (clima == Clima::CHUVA ? 0.0015 : 0.0),
                    0.0, 0.03
                );
                if (sorteio(_gerador) < chanceErro) {
                    estado.tempo += 1.5 + 4.0 * sorteio(_gerador);
                    ++estado.errosPista;
                }
            }

            estado.desgastePneu = std::min(
                100.0,
                estado.desgastePneu +
                    desgastePorVolta(estado.pneu, clima, pista) *
                    (safetyCar ? 0.65 : 1.0)
            );
        }

        if (voltasSafetyCar > 0) {
            --voltasSafetyCar;
        }
        if (incidenteNestaVolta && volta + 1 < corrida.getQtdVoltas()) {
            voltasSafetyCar = std::max(voltasSafetyCar, 2);
        }
    }

    // ========================================
    // REGISTRO DOS RESULTADOS
    // ========================================

    // Inicia o registro oficial somente depois
    // de calcular todas as voltas.
    corrida.iniciar();

    for (PilotoNaPista& estado : participantes) {

        const bool terminou =
            estado.ativo &&
            estado.voltas == corrida.getQtdVoltas();

        std::ostringstream descricao;
        descricao << estado.ocorrencia << " | "
                  << estado.paradas << " pit stop(s)";
        if (estado.paradasLentas > 0) {
            descricao << " | " << estado.paradasLentas << " parada(s) lenta(s)";
        }
        if (estado.paradasClimaticas > 0) {
            descricao << " | " << estado.paradasClimaticas
                      << " parada(s) por clima";
        }
        if (estado.errosPista > 0) {
            descricao << " | " << estado.errosPista << " erro(s) de pilotagem";
        }
        if (totalSafetyCar > 0) {
            descricao << " | Safety Car: " << totalSafetyCar << " volta(s)";
        }
        if (mudancasClima > 0) {
            descricao << " | Mudancas de clima: " << mudancasClima;
        }

        corrida.adicionarResultado(
            Resultado(
                *estado.piloto,
                0,
                estado.tempo,
                terminou,
                0,
                estado.voltas,
                descricao.str()
            )
        );
    }

    // ========================================
    // FINALIZACAO DA CORRIDA
    // ========================================

    // Classifica os pilotos, atribui pontos
    // e encerra oficialmente o GP.
    corrida.finalizar();

    // Os planos da Mercedes valem apenas para o GP disputado.
    limparEstrategias();
}

// ============================================================
// PERSISTENCIA INTERNA DO SIMULADOR
// ============================================================
// Os dados privados permanecem encapsulados nesta classe.

void SimuladorDesempenho::salvarEstado(std::ostream& saida) const {
    saida << "CONFIG " << _config.variacaoVolta << ' '
          << _config.probabilidadeFalhaBase << ' '
          << _config.consumoPorKm << '\n';

    std::ostringstream gerador;
    gerador << _gerador;
    saida << "GERADOR " << std::quoted(gerador.str()) << '\n';

    saida << "PLANOS " << _estrategiasPilotos.size() << '\n';
    for (const auto& [id, plano] : _estrategiasPilotos) {
        saida << "PLANO " << std::quoted(id) << ' '
              << static_cast<int>(plano.inicial) << ' '
              << static_cast<int>(plano.depois) << ' '
              << plano.voltaParada << '\n';
    }

    saida << "BONUSPILOTOS " << _ajustesPilotos.size() << '\n';
    for (const auto& [id, bonus] : _ajustesPilotos) {
        saida << "BONUSPILOTO " << std::quoted(id) << ' '
              << bonus << '\n';
    }

    saida << "BONUSEQUIPES " << _ajustesEquipes.size() << '\n';
    for (const auto& [id, bonus] : _ajustesEquipes) {
        saida << "BONUSEQUIPE " << std::quoted(id) << ' '
              << bonus << '\n';
    }
}

void SimuladorDesempenho::carregarEstado(std::istream& entrada) {
    auto etiqueta = [&entrada](const std::string& esperada) {
        std::string encontrada;
        if (!(entrada >> encontrada) || encontrada != esperada) {
            throw std::runtime_error("Estado do simulador: campo " + esperada);
        }
    };
    auto quantidade = [&entrada](std::size_t limite) {
        std::size_t valor = 0;
        if (!(entrada >> valor) || valor > limite) {
            throw std::runtime_error("Quantidade invalida no simulador.");
        }
        return valor;
    };

    etiqueta("CONFIG");
    ConfiguracaoSimulacao config;
    if (!(entrada >> config.variacaoVolta
          >> config.probabilidadeFalhaBase >> config.consumoPorKm)) {
        throw std::runtime_error("Configuracao do simulador incompleta.");
    }

    // O construtor valida probabilidades e outros parametros.
    SimuladorDesempenho recuperado(0, config);

    etiqueta("GERADOR");
    std::string estadoGerador;
    if (!(entrada >> std::quoted(estadoGerador))) {
        throw std::runtime_error("Gerador ausente.");
    }
    std::istringstream fluxo(estadoGerador);
    std::string sobra;
    if (!(fluxo >> recuperado._gerador) || (fluxo >> sobra)) {
        throw std::runtime_error("Gerador aleatorio invalido.");
    }

    etiqueta("PLANOS");
    for (std::size_t i = 0, n = quantidade(100); i < n; ++i) {
        etiqueta("PLANO");
        std::string id;
        int inicial = 0, depois = 0, volta = -1;
        if (!(entrada >> std::quoted(id) >> inicial >> depois >> volta) ||
            inicial < 1 || inicial > 5 || depois < 1 || depois > 5 ||
            volta < 0 || id.empty() || recuperado._estrategiasPilotos.count(id)) {
            throw std::runtime_error("Plano de pneus invalido.");
        }
        recuperado.definirEstrategia(id, {
            static_cast<CompostoPneu>(inicial),
            static_cast<CompostoPneu>(depois), volta
        });
    }

    etiqueta("BONUSPILOTOS");
    for (std::size_t i = 0, n = quantidade(100); i < n; ++i) {
        etiqueta("BONUSPILOTO");
        std::string id;
        double bonus = 0.0;
        if (!(entrada >> std::quoted(id) >> bonus) || id.empty() ||
            !std::isfinite(bonus) || bonus < -1.5 || bonus > 1.5 ||
            !recuperado._ajustesPilotos.emplace(id, bonus).second) {
            throw std::runtime_error("Bonus de piloto invalido.");
        }
    }

    etiqueta("BONUSEQUIPES");
    for (std::size_t i = 0, n = quantidade(100); i < n; ++i) {
        etiqueta("BONUSEQUIPE");
        std::string id;
        double bonus = 0.0;
        if (!(entrada >> std::quoted(id) >> bonus) || id.empty() ||
            !std::isfinite(bonus) || bonus < -1.5 || bonus > 1.5 ||
            !recuperado._ajustesEquipes.emplace(id, bonus).second) {
            throw std::runtime_error("Bonus de equipe invalido.");
        }
    }

    *this = std::move(recuperado);
}
