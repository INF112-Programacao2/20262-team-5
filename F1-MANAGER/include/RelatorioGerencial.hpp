
#ifndef RELATORIO_GERENCIAL_HPP
#define RELATORIO_GERENCIAL_HPP

#include <string>

class Campeonato;

// Consolida informacoes da temporada sem modificar o estado do jogo.
class RelatorioGerencial {
public:
    // Gera um retrato textual do estado atual do campeonato e da Mercedes.
    static std::string gerar(const Campeonato& campeonato);

    // Exporta o mesmo conteudo em um arquivo de texto UTF-8.
    static void exportar(const Campeonato& campeonato,
                         const std::string& caminho);
};

#endif
