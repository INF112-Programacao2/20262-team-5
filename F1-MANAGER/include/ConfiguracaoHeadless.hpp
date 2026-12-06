#ifndef CONFIGURACAO_HEADLESS_HPP
#define CONFIGURACAO_HEADLESS_HPP
#include <cstdint>
#include <string>
enum class ModoHeadless { Temporada, Aleatorio, Arquivo };
struct ConfiguracaoHeadless {
    ModoHeadless modo = ModoHeadless::Temporada;
    std::uint32_t semente = 42;
    std::string arquivoEntrada;
    bool exibirAjuda = false;
    static ConfiguracaoHeadless lerArgumentos(int argc, char* argv[]);
    static void mostrarAjuda();
};
#endif
