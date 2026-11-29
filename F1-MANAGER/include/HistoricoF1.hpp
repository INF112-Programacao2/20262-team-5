
#ifndef HISTORICO_F1_HPP
#define HISTORICO_F1_HPP

#include <cstddef>
#include <string>
#include <vector>

// Situacoes possiveis de um piloto em uma corrida.
enum class SituacaoHistorica {
    CLASSIFICADO,
    ABANDONOU,
    NAO_LARGOU,
    DESCLASSIFICADO,
    NAO_CLASSIFICADO
};

// Guarda o resultado de um piloto em um GP.
struct ResultadoHistorico {
    int ano = 0;
    int rodada = 0;

    std::string gpId;
    std::string pilotoId;
    std::string equipeId;
    std::string equipeOriginal;

    int largada = 0;
    int chegada = 0;
    int voltas = 0;
    int qualificacao = 0;

    double pontos = 0.0;

    SituacaoHistorica situacao =
        SituacaoHistorica::NAO_CLASSIFICADO;

    std::string motivo;
};

// Reune as estatisticas de um piloto ou equipe.
struct ResumoHistorico {
    std::string id;

    int gps = 0;
    int largadas = 0;
    int classificados = 0;

    int abandonos = 0;
    int naoLargadas = 0;
    int desclassificacoes = 0;

    int vitorias = 0;
    int podios = 0;

    double pontos = 0.0;
    double mediaGrid = 0.0;
    double mediaChegada = 0.0;
    double taxaClassificacao = 0.0;
};

// Armazena e consulta os resultados historicos.
class BancoHistoricoF1 {
private:
    std::vector<ResultadoHistorico> _resultados;

public:
    void carregar(
        const std::string& caminho =
            "data/historico/resultados_2022_2025.csv"
    );

    std::vector<ResultadoHistorico> historicoPiloto(
        const std::string& idPiloto
    ) const;

    ResumoHistorico resumirPiloto(
        const std::string& idPiloto
    ) const;

    ResumoHistorico resumirEquipe(
        const std::string& idEquipe
    ) const;

    std::size_t quantidadeResultados() const;

    std::size_t quantidadeGps() const;

    std::size_t quantidadeGps(int ano) const;

    const std::vector<ResultadoHistorico>& resultados() const;
};

// Informa quantos dados foram importados.
struct ResumoImportacaoF1 {
    std::size_t gps = 0;
    std::size_t resultados = 0;
};

// Converte os CSVs externos para o formato do F1 Manager.
class ImportadorHistoricoF1 {
public:
    static ResumoImportacaoF1 importar(
        const std::string& pastaF1DB =
            "data/historico/f1db",

        const std::string& destino =
            "data/historico/resultados_2022_2025.csv",

        int primeiroAno = 2022,
        int ultimoAno = 2025
    );
};

#endif
