
#ifndef INTEGRACAO_DASHBOARD_HPP
#define INTEGRACAO_DASHBOARD_HPP

#include <string>
#include <map>
#include <algorithm>
#include <cctype>

#include "../Campeonato.hpp"
#include "Dashboard.hpp"

class IntegracaoDashboard {
private:
    Campeonato& campeonato;

    std::string codigoEquipe(
        std::string nome
    ) const {
        for (char& caractere : nome) {
            if (caractere == ' ' || caractere == '-') {
                caractere = '_';
            } else {
                caractere = static_cast<char>(
                    std::tolower(
                        static_cast<unsigned char>(
                            caractere
                        )
                    )
                );
            }
        }

        return nome;
    }

    std::string codigoPiloto(
        const std::string& nome
    ) const {
        static const std::map<
            std::string, std::string
        > codigos = {
            {"George Russell", "rus"},
            {"Kimi Antonelli", "ant"},
            {"Lewis Hamilton", "ham"},
            {"Charles Leclerc", "lec"},
            {"Max Verstappen", "ver"},
            {"Isack Hadjar", "had"},
            {"Lando Norris", "nor"},
            {"Oscar Piastri", "pia"},
            {"Fernando Alonso", "alo"},
            {"Lance Stroll", "str"},
            {"Carlos Sainz", "sai"},
            {"Alexander Albon", "alb"},
            {"Alex Albon", "alb"},
            {"Pierre Gasly", "gas"},
            {"Franco Colapinto", "col"},
            {"Liam Lawson", "law"},
            {"Arvid Lindblad", "lin"},
            {"Oliver Bearman", "bea"},
            {"Esteban Ocon", "oco"},
            {"Gabriel Bortoleto", "bor"},
            {"Nico Hulkenberg", "hul"},
            {"Nico Hülkenberg", "hul"},
            {"Sergio Perez", "per"},
            {"Sergio Pérez", "per"},
            {"Valtteri Bottas", "bot"}
        };

        const auto it = codigos.find(nome);

        return it != codigos.end()
            ? it->second
            : "";
    }

    std::string nacionalidade(
        const std::string& codigo
    ) const {
        static const std::map<
            std::string, std::string
        > paises = {
            {"rus", "GB"},
            {"ant", "IT"},
            {"ham", "GB"},
            {"lec", "MC"},
            {"ver", "NL"},
            {"had", "FR"},
            {"nor", "GB"},
            {"pia", "AU"},
            {"alo", "ES"},
            {"str", "CA"},
            {"sai", "ES"},
            {"alb", "TH"},
            {"gas", "FR"},
            {"col", "AR"},
            {"law", "NZ"},
            {"lin", "GB"},
            {"bea", "GB"},
            {"oco", "FR"},
            {"bor", "BR"},
            {"hul", "DE"},
            {"per", "MX"},
            {"bot", "FI"}
        };

        auto it = paises.find(codigo);

        return it != paises.end()
            ? it->second
            : "";
    }

    std::string codigoPais(
        const std::string& pais
    ) const {
        static const std::map<
            std::string, std::string
        > paises = {
            {"Brasil", "BR"},
            {"Australia", "AU"},
            {"Austrália", "AU"},
            {"Bahrain", "BH"},
            {"Bahrein", "BH"},
            {"China", "CN"},
            {"Japao", "JP"},
            {"Japão", "JP"},
            {"Arabia Saudita", "SA"},
            {"Arábia Saudita", "SA"},
            {"Estados Unidos", "US"},
            {"Canada", "CA"},
            {"Canadá", "CA"},
            {"Monaco", "MC"},
            {"Mônaco", "MC"},
            {"Espanha", "ES"},
            {"Austria", "AT"},
            {"Áustria", "AT"},
            {"Reino Unido", "GB"},
            {"Inglaterra", "GB"},
            {"Hungria", "HU"},
            {"Belgica", "BE"},
            {"Bélgica", "BE"},
            {"Holanda", "NL"},
            {"Paises Baixos", "NL"},
            {"Italia", "IT"},
            {"Itália", "IT"},
            {"Azerbaijao", "AZ"},
            {"Azerbaijão", "AZ"},
            {"Singapura", "SG"},
            {"Mexico", "MX"},
            {"México", "MX"},
            {"Catar", "QA"},
            {"Qatar", "QA"},
            {"Emirados Arabes Unidos", "AE"}
        };

        auto it = paises.find(pais);

        return it != paises.end()
            ? it->second
            : pais;
    }

    void carregarPilotos(
        DadosDashboard& dados
    ) {
        const auto pilotos =
            campeonato.getMercedes().listarPilotos();

        for (const auto& piloto : pilotos) {
            if (!piloto)
                continue;

            PilotoDashboard informacoes;

            const std::string nome =
                piloto->getNome();

            const auto separador =
                nome.find_last_of(' ');

            informacoes.nome =
                separador == std::string::npos
                    ? nome
                    : nome.substr(0, separador);

            informacoes.sobrenome =
                separador == std::string::npos
                    ? ""
                    : nome.substr(separador + 1);

            informacoes.codigo =
                codigoPiloto(nome);

            informacoes.equipe = "mercedes";

            informacoes.nacionalidade =
                nacionalidade(informacoes.codigo);

            informacoes.pontos =
                piloto->getPontos();

            try {
                informacoes.numero =
                    std::stoi(piloto->getId());
            } catch (...) {
                informacoes.numero = 0;
            }

            dados.pilotos.push_back(informacoes);
        }
    }

    void carregarClassificacao(
        DadosDashboard& dados
    ) {
        const auto classificacao =
            campeonato.calcularClassificacao();

        for (const auto& equipe :
             classificacao.equipes) {

            EquipeDashboard informacoes;

            informacoes.nome = equipe.equipe;

            informacoes.codigo =
                codigoEquipe(equipe.equipe);

            informacoes.pontos = equipe.pontos;

            dados.classificacao.push_back(
                informacoes
            );
        }
    }

    void carregarFinanceiro(
        DadosDashboard& dados
    ) {
        const auto& financeiro =
            campeonato.getMercedes().getFinanceiro();

        dados.saldo =
            financeiro.getSaldo();

        dados.receitas =
            financeiro.getReceitasTotais();

        dados.despesas =
            financeiro.getDespesasTotais();
    }

    void carregarProximoGP(
        DadosDashboard& dados
    ) {
        const Corrida* corrida =
            campeonato.getCorridaAtual();

        if (!corrida) {
            dados.proximoGP.nome =
                "TEMPORADA ENCERRADA";

            return;
        }

        auto circuito = corrida->getCircuito();

        dados.data = corrida->getData();

        dados.proximoGP.nome =
            circuito.getPais();

        dados.proximoGP.circuito =
            circuito.getNome();

        dados.proximoGP.pais =
            codigoPais(circuito.getPais());

        dados.proximoGP.data =
            corrida->getData();

        dados.proximoGP.etapa =
            static_cast<int>(
                campeonato.getEtapaAtual() + 1
            );

        dados.proximoGP.voltas =
            corrida->getQtdVoltas();
    }

public:
    explicit IntegracaoDashboard(
        Campeonato& campeonato
    ) : campeonato(campeonato) {}

    DadosDashboard atualizar() {
        DadosDashboard dados;

        dados.temporada = std::to_string(
            campeonato.getTemporada()
        );

        dados.objetivo =
            "Campeonato de construtores";

        carregarPilotos(dados);
        carregarClassificacao(dados);
        carregarFinanceiro(dados);
        carregarProximoGP(dados);

        return dados;
    }
};

#endif
