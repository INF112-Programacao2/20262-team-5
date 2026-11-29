
#include "HistoricoF1.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {

using Linha = std::vector<std::string>;

struct Csv {
    std::unordered_map<std::string, std::size_t> colunas;
    std::vector<Linha> linhas;

    std::string valor(
        const Linha& linha,
        const std::string& nome
    ) const {
        auto coluna = colunas.find(nome);

        if (coluna == colunas.end()) {
            throw std::runtime_error(
                "Coluna ausente no CSV: " + nome
            );
        }

        return linha[coluna->second];
    }
};

Linha separarLinha(const std::string& texto) {
    Linha campos;
    std::string atual;
    bool entreAspas = false;

    for (std::size_t i = 0; i < texto.size(); ++i) {
        char letra = texto[i];

        if (letra == '"') {
            if (entreAspas && i + 1 < texto.size() &&
                texto[i + 1] == '"') {
                atual += '"';
                ++i;
            } else {
                entreAspas = !entreAspas;
            }
        } else if (letra == ',' && !entreAspas) {
            campos.push_back(atual);
            atual.clear();
        } else {
            atual += letra;
        }
    }

    if (entreAspas) {
        throw std::runtime_error(
            "Linha CSV com aspas abertas"
        );
    }

    if (!atual.empty() && atual.back() == '\r') {
        atual.pop_back();
    }

    campos.push_back(atual);
    return campos;
}

std::string formatarCampo(const std::string& valor) {
    if (valor.find_first_of(",\"\r\n") == std::string::npos) {
        return valor;
    }

    std::string formatado = "\"";

    for (char letra : valor) {
        if (letra == '"') {
            formatado += '"';
        }

        formatado += letra;
    }

    return formatado + '"';
}

Csv lerCsv(const std::string& caminho) {
    std::ifstream arquivo(caminho);

    if (!arquivo) {
        throw std::runtime_error(
            "Nao foi possivel abrir: " + caminho
        );
    }

    std::string texto;

    if (!std::getline(arquivo, texto)) {
        throw std::runtime_error(
            "CSV vazio: " + caminho
        );
    }

    // Remove o BOM UTF-8, caso exista.
    if (texto.size() >= 3 &&
        static_cast<unsigned char>(texto[0]) == 0xEF &&
        static_cast<unsigned char>(texto[1]) == 0xBB &&
        static_cast<unsigned char>(texto[2]) == 0xBF) {
        texto.erase(0, 3);
    }

    Csv csv;
    Linha cabecalho = separarLinha(texto);

    for (std::size_t i = 0; i < cabecalho.size(); ++i) {
        if (cabecalho[i].empty() ||
            !csv.colunas.emplace(cabecalho[i], i).second) {
            throw std::runtime_error(
                "Cabecalho invalido em: " + caminho
            );
        }
    }

    std::size_t numeroLinha = 1;

    while (std::getline(arquivo, texto)) {
        ++numeroLinha;

        if (texto.empty() || texto == "\r") {
            continue;
        }

        Linha linha = separarLinha(texto);

        if (linha.size() != cabecalho.size()) {
            throw std::runtime_error(
                "Quantidade de colunas invalida na linha " +
                std::to_string(numeroLinha)
            );
        }

        csv.linhas.push_back(std::move(linha));
    }

    if (arquivo.bad()) {
        throw std::runtime_error(
            "Erro na leitura do CSV: " + caminho
        );
    }

    return csv;
}

int lerInteiro(
    const std::string& texto,
    int minimo,
    int maximo
) {
    if (texto.empty()) {
        return 0;
    }

    try {
        std::size_t caracteres = 0;
        int valor = std::stoi(texto, &caracteres);

        if (caracteres == texto.size() &&
            valor >= minimo && valor <= maximo) {
            return valor;
        }
    } catch (const std::exception&) {
        // A mensagem de erro e padronizada abaixo.
    }

    throw std::runtime_error(
        "Numero inteiro invalido: " + texto
    );
}

double lerPontos(const std::string& texto) {
    if (texto.empty()) {
        return 0.0;
    }

    try {
        std::size_t caracteres = 0;
        double valor = std::stod(texto, &caracteres);

        if (caracteres == texto.size() &&
            std::isfinite(valor) &&
            valor >= 0.0 && valor <= 100.0) {
            return valor;
        }
    } catch (const std::exception&) {
        // A mensagem de erro e padronizada abaixo.
    }

    throw std::runtime_error(
        "Pontuacao invalida: " + texto
    );
}

// Os IDs ativos sao os utilizados no campeonato ficticio de 2026.
std::string idPiloto(const std::string& idF1DB) {
    static const std::unordered_map<std::string, std::string> ids = {
        {"george-russell", "63"},
        {"kimi-antonelli", "12"},
        {"lando-norris", "1"},
        {"oscar-piastri", "81"},
        {"max-verstappen", "3"},
        {"isack-hadjar", "6"},
        {"charles-leclerc", "16"},
        {"lewis-hamilton", "44"},
        {"fernando-alonso", "14"},
        {"lance-stroll", "18"},
        {"pierre-gasly", "10"},
        {"franco-colapinto", "43"},
        {"alexander-albon", "23"},
        {"carlos-sainz-jr", "55"},
        {"esteban-ocon", "31"},
        {"oliver-bearman", "87"},
        {"liam-lawson", "30"},
        {"arvid-lindblad", "41"},
        {"nico-hulkenberg", "27"},
        {"gabriel-bortoleto", "5"},
        {"sergio-perez", "11"},
        {"valtteri-bottas", "77"}
    };

    auto encontrado = ids.find(idF1DB);

    if (encontrado != ids.end()) {
        return encontrado->second;
    }

    return idF1DB;
}

std::string idEquipe(const std::string& idF1DB) {
    static const std::unordered_map<std::string, std::string> ids = {
        {"red-bull", "redbull"},
        {"alphatauri", "racingbulls"},
        {"rb", "racingbulls"},
        {"racing-bulls", "racingbulls"},
        {"alfa-romeo", "audi"},
        {"kick-sauber", "audi"},
        {"sauber", "audi"},
        {"aston-martin", "aston"}
    };

    auto encontrado = ids.find(idF1DB);

    if (encontrado != ids.end()) {
        return encontrado->second;
    }

    return idF1DB;
}

SituacaoHistorica situacaoDaCorrida(
    const std::string& texto,
    int chegada
) {
    if (texto == "DNS" || texto == "WD" ||
        texto == "DNQ" || texto == "DNP" ||
        texto == "DNPQ") {
        return SituacaoHistorica::NAO_LARGOU;
    }

    if (texto == "DSQ" || texto == "EX") {
        return SituacaoHistorica::DESCLASSIFICADO;
    }

    if (texto == "DNF") {
        return SituacaoHistorica::ABANDONOU;
    }

    if (texto == "NC") {
        return SituacaoHistorica::NAO_CLASSIFICADO;
    }

    if (chegada > 0) {
        return SituacaoHistorica::CLASSIFICADO;
    }

    throw std::runtime_error(
        "Situacao desconhecida: " + texto
    );
}

SituacaoHistorica lerSituacao(
    const std::string& texto
) {
    if (texto == "CLASSIFICADO") {
        return SituacaoHistorica::CLASSIFICADO;
    }

    if (texto == "DNF") {
        return SituacaoHistorica::ABANDONOU;
    }

    if (texto == "DNS") {
        return SituacaoHistorica::NAO_LARGOU;
    }

    if (texto == "DSQ") {
        return SituacaoHistorica::DESCLASSIFICADO;
    }

    if (texto == "NC") {
        return SituacaoHistorica::NAO_CLASSIFICADO;
    }

    throw std::runtime_error(
        "Situacao historica invalida: " + texto
    );
}

std::string escreverSituacao(
    SituacaoHistorica situacao
) {
    switch (situacao) {
        case SituacaoHistorica::CLASSIFICADO:
            return "CLASSIFICADO";

        case SituacaoHistorica::ABANDONOU:
            return "DNF";

        case SituacaoHistorica::NAO_LARGOU:
            return "DNS";

        case SituacaoHistorica::DESCLASSIFICADO:
            return "DSQ";

        case SituacaoHistorica::NAO_CLASSIFICADO:
            return "NC";
    }

    throw std::runtime_error(
        "Situacao historica desconhecida"
    );
}

std::string chaveGP(
    int ano,
    const std::string& gp
) {
    return std::to_string(ano) + ":" + gp;
}

ResultadoHistorico lerResultado(
    const Csv& csv,
    const Linha& linha
) {
    ResultadoHistorico resultado;

    resultado.ano =
        lerInteiro(csv.valor(linha, "ano"), 1950, 2100);

    resultado.rodada =
        lerInteiro(csv.valor(linha, "rodada"), 1, 40);

    resultado.gpId =
        csv.valor(linha, "gp_id");

    resultado.pilotoId =
        csv.valor(linha, "piloto_id");

    resultado.equipeId =
        csv.valor(linha, "equipe_id");

    resultado.equipeOriginal =
        csv.valor(linha, "equipe_original");

    resultado.largada =
        lerInteiro(csv.valor(linha, "largada"), 0, 30);

    resultado.chegada =
        lerInteiro(csv.valor(linha, "chegada"), 0, 30);

    resultado.situacao =
        lerSituacao(csv.valor(linha, "situacao"));

    resultado.voltas =
        lerInteiro(csv.valor(linha, "voltas"), 0, 500);

    resultado.pontos =
        lerPontos(csv.valor(linha, "pontos"));

    resultado.qualificacao =
        lerInteiro(csv.valor(linha, "qualificacao"), 0, 30);

    resultado.motivo =
        csv.valor(linha, "motivo");

    return resultado;
}

void validarResultado(
    const ResultadoHistorico& resultado,
    std::unordered_set<std::string>& pilotos,
    std::unordered_set<std::string>& posicoes
) {
    bool classificado =
        resultado.situacao == SituacaoHistorica::CLASSIFICADO;

    if (resultado.gpId.empty() ||
        resultado.pilotoId.empty() ||
        resultado.equipeId.empty() ||
        resultado.equipeOriginal.empty() ||
        ((resultado.chegada > 0) != classificado)) {
        throw std::runtime_error(
            "Dados historicos inconsistentes"
        );
    }

    std::string gp =
        chaveGP(resultado.ano, resultado.gpId);

    std::string chavePiloto =
        gp + ":" + resultado.pilotoId;

    if (!pilotos.insert(chavePiloto).second) {
        throw std::runtime_error(
            "Piloto duplicado em: " + gp
        );
    }

    if (resultado.chegada > 0) {
        std::string chavePosicao =
            gp + ":" + std::to_string(resultado.chegada);

        if (!posicoes.insert(chavePosicao).second) {
            throw std::runtime_error(
                "Posicao repetida em: " + gp
            );
        }
    }
}

ResumoHistorico criarResumo(
    const std::vector<ResultadoHistorico>& resultados,
    const std::string& id,
    bool porPiloto
) {
    ResumoHistorico resumo;
    resumo.id = id;

    double totalGrid = 0.0;
    double totalChegada = 0.0;
    int quantidadeGrid = 0;

    for (const auto& resultado : resultados) {
        std::string idAtual =
            porPiloto ? resultado.pilotoId : resultado.equipeId;

        if (idAtual != id) {
            continue;
        }

        ++resumo.gps;
        resumo.pontos += resultado.pontos;

        if (resultado.situacao == SituacaoHistorica::NAO_LARGOU) {
            ++resumo.naoLargadas;
            continue;
        }

        ++resumo.largadas;

        if (resultado.largada > 0) {
            totalGrid += resultado.largada;
            ++quantidadeGrid;
        }

        if (resultado.situacao == SituacaoHistorica::CLASSIFICADO) {
            ++resumo.classificados;
            totalChegada += resultado.chegada;

            if (resultado.chegada == 1) {
                ++resumo.vitorias;
            }

            if (resultado.chegada <= 3) {
                ++resumo.podios;
            }
        } else if (resultado.situacao == SituacaoHistorica::ABANDONOU) {
            ++resumo.abandonos;
        } else if (resultado.situacao ==
                   SituacaoHistorica::DESCLASSIFICADO) {
            ++resumo.desclassificacoes;
        }
    }

    if (quantidadeGrid > 0) {
        resumo.mediaGrid = totalGrid / quantidadeGrid;
    }

    if (resumo.classificados > 0) {
        resumo.mediaChegada =
            totalChegada / resumo.classificados;
    }

    if (resumo.largadas > 0) {
        resumo.taxaClassificacao =
            static_cast<double>(resumo.classificados) /
            resumo.largadas;
    }

    return resumo;
}

struct DadosGP {
    int ano = 0;
    int rodada = 0;
    std::string nome;
};

using ListaGps = std::unordered_map<int, DadosGP>;

ListaGps carregarGps(
    const Csv& csv,
    int primeiroAno,
    int ultimoAno
) {
    ListaGps gps;
    std::unordered_set<std::string> nomes;

    for (const auto& linha : csv.linhas) {
        int ano =
            lerInteiro(csv.valor(linha, "year"), 1950, 2100);

        if (ano < primeiroAno || ano > ultimoAno) {
            continue;
        }

        int id =
            lerInteiro(csv.valor(linha, "id"), 1, 200000);

        int rodada =
            lerInteiro(csv.valor(linha, "round"), 1, 40);

        std::string nome =
            csv.valor(linha, "grandPrixId");

        bool gpDuplicado =
            !gps.emplace(id, DadosGP{ano, rodada, nome}).second;

        bool nomeDuplicado =
            !nomes.insert(chaveGP(ano, nome)).second;

        if (nome.empty() || gpDuplicado || nomeDuplicado) {
            throw std::runtime_error(
                "GP duplicado ou invalido no CSV original"
            );
        }
    }

    if (gps.empty()) {
        throw std::runtime_error(
            "Nenhum GP encontrado no periodo"
        );
    }

    return gps;
}

ResultadoHistorico converterResultado(
    const Csv& csv,
    const Linha& linha,
    const DadosGP& gp
) {
    int ano =
        lerInteiro(csv.valor(linha, "year"), 1950, 2100);

    int rodada =
        lerInteiro(csv.valor(linha, "round"), 1, 40);

    if (ano != gp.ano || rodada != gp.rodada) {
        throw std::runtime_error(
            "Ano ou rodada diferente entre corrida e resultado"
        );
    }

    ResultadoHistorico resultado;

    resultado.ano = gp.ano;
    resultado.rodada = gp.rodada;
    resultado.gpId = gp.nome;

    resultado.pilotoId =
        idPiloto(csv.valor(linha, "driverId"));

    resultado.equipeOriginal =
        csv.valor(linha, "constructorId");

    resultado.equipeId =
        idEquipe(resultado.equipeOriginal);

    resultado.largada =
        lerInteiro(csv.valor(linha, "gridPositionNumber"), 0, 30);

    resultado.chegada =
        lerInteiro(csv.valor(linha, "positionNumber"), 0, 30);

    resultado.situacao =
        situacaoDaCorrida(
            csv.valor(linha, "positionText"),
            resultado.chegada
        );

    resultado.voltas =
        lerInteiro(csv.valor(linha, "laps"), 0, 500);

    resultado.pontos =
        lerPontos(csv.valor(linha, "points"));

    resultado.qualificacao =
        lerInteiro(
            csv.valor(linha, "qualificationPositionNumber"),
            0,
            30
        );

    resultado.motivo =
        csv.valor(linha, "reasonRetired");

    return resultado;
}

struct ItemImportado {
    int ano = 0;
    int rodada = 0;
    int ordem = 0;
    ResultadoHistorico resultado;
};

std::vector<ItemImportado> carregarResultados(
    const Csv& csv,
    const ListaGps& gps
) {
    std::vector<ItemImportado> itens;

    std::unordered_map<int, int> quantidadePorGp;
    std::unordered_set<std::string> pilotos;

    for (const auto& linha : csv.linhas) {
        int idGP =
            lerInteiro(csv.valor(linha, "raceId"), 1, 200000);

        auto encontrado = gps.find(idGP);

        if (encontrado == gps.end()) {
            continue;
        }

        const DadosGP& gp = encontrado->second;

        ResultadoHistorico resultado =
            converterResultado(csv, linha, gp);

        std::string chave =
            std::to_string(idGP) + ":" + resultado.pilotoId;

        bool repetido = !pilotos.insert(chave).second;

        bool classificado =
            resultado.situacao == SituacaoHistorica::CLASSIFICADO;

        if (resultado.pilotoId.empty() ||
            resultado.equipeOriginal.empty() ||
            repetido ||
            ((resultado.chegada > 0) != classificado)) {
            throw std::runtime_error(
                "Resultado duplicado ou invalido no GP " + gp.nome
            );
        }

        int ordem =
            lerInteiro(
                csv.valor(linha, "positionDisplayOrder"),
                1,
                100
            );

        itens.push_back({
            gp.ano,
            gp.rodada,
            ordem,
            std::move(resultado)
        });

        ++quantidadePorGp[idGP];
    }

    for (const auto& [id, gp] : gps) {
        if (quantidadePorGp[id] < 2) {
            throw std::runtime_error(
                "Faltam resultados do GP " + gp.nome
            );
        }
    }

    std::sort(
        itens.begin(),
        itens.end(),
        [](const ItemImportado& a, const ItemImportado& b) {
            if (a.ano != b.ano) {
                return a.ano < b.ano;
            }

            if (a.rodada != b.rodada) {
                return a.rodada < b.rodada;
            }

            return a.ordem < b.ordem;
        }
    );

    return itens;
}

void salvarResultado(
    std::ofstream& arquivo,
    const ResultadoHistorico& resultado
) {
    arquivo
        << resultado.ano << ','
        << resultado.rodada << ','
        << formatarCampo(resultado.gpId) << ','
        << formatarCampo(resultado.pilotoId) << ','
        << formatarCampo(resultado.equipeId) << ','
        << formatarCampo(resultado.equipeOriginal) << ','
        << resultado.largada << ','
        << resultado.chegada << ','
        << escreverSituacao(resultado.situacao) << ','
        << resultado.voltas << ','
        << resultado.pontos << ','
        << resultado.qualificacao << ','
        << formatarCampo(resultado.motivo) << '\n';
}

void salvarHistorico(
    const std::string& destino,
    const std::vector<ItemImportado>& itens,
    std::size_t quantidadeGps
) {
    std::string temporario = destino + ".tmp";

    {
        std::ofstream arquivo(temporario);

        if (!arquivo) {
            throw std::runtime_error(
                "Nao foi possivel criar: " + temporario
            );
        }

        arquivo
            << "ano,rodada,gp_id,piloto_id,equipe_id,equipe_original,"
               "largada,chegada,situacao,voltas,pontos,qualificacao,motivo\n";

        for (const auto& item : itens) {
            salvarResultado(arquivo, item.resultado);
        }

        if (!arquivo) {
            throw std::runtime_error(
                "Falha ao escrever historico"
            );
        }
    }

    // O arquivo antigo so e substituido apos a validacao.
    try {
        BancoHistoricoF1 banco;
        banco.carregar(temporario);

        if (banco.quantidadeGps() != quantidadeGps ||
            banco.quantidadeResultados() != itens.size()) {
            throw std::runtime_error(
                "CSV importado nao passou na validacao"
            );
        }
    } catch (...) {
        std::remove(temporario.c_str());
        throw;
    }

    if (std::rename(temporario.c_str(), destino.c_str()) != 0) {
        std::remove(temporario.c_str());

        throw std::runtime_error(
            "Nao foi possivel salvar: " + destino
        );
    }
}

} // namespace

void BancoHistoricoF1::carregar(
    const std::string& caminho
) {
    Csv csv = lerCsv(caminho);

    std::vector<ResultadoHistorico> novosResultados;
    std::unordered_set<std::string> pilotos;
    std::unordered_set<std::string> posicoes;

    for (const auto& linha : csv.linhas) {
        ResultadoHistorico resultado =
            lerResultado(csv, linha);

        validarResultado(resultado, pilotos, posicoes);
        novosResultados.push_back(std::move(resultado));
    }

    if (novosResultados.empty()) {
        throw std::runtime_error(
            "Historico sem resultados"
        );
    }

    _resultados.swap(novosResultados);
}

std::vector<ResultadoHistorico>
BancoHistoricoF1::historicoPiloto(
    const std::string& idPiloto
) const {
    std::vector<ResultadoHistorico> historico;

    for (const auto& resultado : _resultados) {
        if (resultado.pilotoId == idPiloto) {
            historico.push_back(resultado);
        }
    }

    std::sort(
        historico.begin(),
        historico.end(),
        [](const ResultadoHistorico& a, const ResultadoHistorico& b) {
            if (a.ano != b.ano) {
                return a.ano < b.ano;
            }

            return a.rodada < b.rodada;
        }
    );

    return historico;
}

ResumoHistorico BancoHistoricoF1::resumirPiloto(
    const std::string& idPiloto
) const {
    return criarResumo(_resultados, idPiloto, true);
}

ResumoHistorico BancoHistoricoF1::resumirEquipe(
    const std::string& idEquipe
) const {
    return criarResumo(_resultados, idEquipe, false);
}

std::size_t BancoHistoricoF1::quantidadeResultados() const {
    return _resultados.size();
}

std::size_t BancoHistoricoF1::quantidadeGps() const {
    std::unordered_set<std::string> gps;

    for (const auto& resultado : _resultados) {
        gps.insert(
            chaveGP(resultado.ano, resultado.gpId)
        );
    }

    return gps.size();
}

std::size_t BancoHistoricoF1::quantidadeGps(
    int ano
) const {
    std::unordered_set<std::string> gps;

    for (const auto& resultado : _resultados) {
        if (resultado.ano == ano) {
            gps.insert(resultado.gpId);
        }
    }

    return gps.size();
}

const std::vector<ResultadoHistorico>&
BancoHistoricoF1::resultados() const {
    return _resultados;
}

ResumoImportacaoF1 ImportadorHistoricoF1::importar(
    const std::string& pastaF1DB,
    const std::string& destino,
    int primeiroAno,
    int ultimoAno
) {
    if (primeiroAno < 1950 ||
        ultimoAno > 2100 ||
        primeiroAno > ultimoAno) {
        throw std::invalid_argument(
            "Intervalo de anos invalido"
        );
    }

    Csv corridas =
        lerCsv(pastaF1DB + "/f1db-races.csv");

    Csv resultados =
        lerCsv(pastaF1DB + "/f1db-races-race-results.csv");

    ListaGps gps =
        carregarGps(corridas, primeiroAno, ultimoAno);

    std::vector<ItemImportado> itens =
        carregarResultados(resultados, gps);

    salvarHistorico(destino, itens, gps.size());

    return {gps.size(), itens.size()};
}
