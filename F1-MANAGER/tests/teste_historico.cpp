
#include "HistoricoF1.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    const auto pasta =
        std::filesystem::temp_directory_path() /
        "f1manager_teste_historico_offline";

    std::filesystem::create_directories(pasta);

    const auto origem = pasta / "f1db";
    std::filesystem::create_directories(origem);

    const auto destino = pasta / "resultados.csv";

    // Dados ficticios para testar a importacao.
    {
        std::ofstream arquivo(origem / "f1db-races.csv");

        arquivo
            << "id,year,round,grandPrixId,officialName\n"
            << "1104,2024,3,australia,Australian Grand Prix\n"
            << "1135,2025,10,canada,Canadian Grand Prix\n"
            << "1152,2026,3,japan,Japanese Grand Prix\n";
    }

    {
        std::ofstream arquivo(
            origem / "f1db-races-race-results.csv"
        );

        arquivo
            << "raceId,year,round,positionDisplayOrder,"
               "positionNumber,positionText,driverId,"
               "constructorId,gridPositionNumber,"
               "qualificationPositionNumber,laps,points,"
               "reasonRetired\n"

            << "1104,2024,3,1,1,1,carlos-sainz-jr,"
               "ferrari,2,2,58,25,\n"

            << "1104,2024,3,2,2,2,charles-leclerc,"
               "ferrari,4,5,58,18,\n"

            << "1104,2024,3,19,,DNF,max-verstappen,"
               "red-bull,1,1,3,,Brakes\n"

            << "1135,2025,10,1,1,1,george-russell,"
               "mercedes,1,1,70,25,\n"

            << "1135,2025,10,3,3,3,kimi-antonelli,"
               "mercedes,4,4,70,15,\n"

            << "1135,2025,10,6,6,6,nico-hulkenberg,"
               "kick-sauber,0,0,68,8,\n"

            << "1135,2025,10,18,,DNF,lando-norris,"
               "mclaren,7,7,67,0,Collision\n"

            << "1135,2025,10,19,,DNS,isack-hadjar,"
               "racing-bulls,12,12,0,0,\n"

            << "1135,2025,10,20,,DSQ,oscar-piastri,"
               "mclaren,3,3,45,0,\n"

            << "1135,2025,10,21,,NC,lance-stroll,"
               "aston-martin,13,13,40,0,"
               "\"Engine, electrical\"\n";
    }

    ResumoImportacaoF1 importado =
        ImportadorHistoricoF1::importar(
            origem.string(),
            destino.string(),
            2024,
            2025
        );

    assert(importado.gps == 2);
    assert(importado.resultados == 10);

    BancoHistoricoF1 banco;
    banco.carregar(destino.string());

    assert(banco.quantidadeGps() == 2);
    assert(banco.quantidadeGps(2024) == 1);
    assert(banco.quantidadeGps(2025) == 1);
    assert(banco.quantidadeResultados() == 10);

    ResumoHistorico russell =
        banco.resumirPiloto("63");

    assert(russell.gps == 1);
    assert(russell.vitorias == 1);
    assert(std::abs(russell.pontos - 25.0) < 0.0001);

    ResumoHistorico mercedes =
        banco.resumirEquipe("mercedes");

    assert(mercedes.gps == 2);
    assert(mercedes.classificados == 2);
    assert(std::abs(mercedes.pontos - 40.0) < 0.0001);

    auto verstappen =
        banco.historicoPiloto("3");

    assert(verstappen.size() == 1);
    assert(
        verstappen[0].situacao ==
        SituacaoHistorica::ABANDONOU
    );
    assert(verstappen[0].equipeId == "redbull");

    auto hulkenberg =
        banco.historicoPiloto("27");

    assert(hulkenberg.size() == 1);
    assert(hulkenberg[0].equipeId == "audi");
    assert(hulkenberg[0].equipeOriginal == "kick-sauber");

    auto piastri =
        banco.historicoPiloto("81");

    assert(
        piastri[0].situacao ==
        SituacaoHistorica::DESCLASSIFICADO
    );

    auto stroll =
        banco.historicoPiloto("18");

    assert(stroll[0].motivo == "Engine, electrical");

    ResumoHistorico hadjar =
        banco.resumirPiloto("6");

    assert(hadjar.naoLargadas == 1);
    assert(hadjar.largadas == 0);

    // Dados invalidos nao devem apagar os resultados ja carregados.
    const auto invalido = pasta / "invalido.csv";

    {
        std::ofstream arquivo(invalido);

        arquivo
            << "ano,rodada,gp_id,piloto_id,equipe_id,"
               "equipe_original,largada,chegada,situacao,"
               "voltas,pontos,qualificacao,motivo\n"

            << "2025,10,canada,63,mercedes,mercedes,"
               "1,1,CLASSIFICADO,70,25,1,\n"

            << "2025,10,canada,63,mercedes,mercedes,"
               "1,1,CLASSIFICADO,70,25,1,\n";
    }

    bool erroEncontrado = false;

    try {
        banco.carregar(invalido.string());
    } catch (const std::runtime_error&) {
        erroEncontrado = true;
    }

    assert(erroEncontrado);
    assert(banco.quantidadeResultados() == 10);

    std::filesystem::remove_all(pasta);

    std::cout
        << "TESTE HISTORICO F1 OFFLINE: OK\n";

    return 0;
}
