#include "ConfiguracaoHeadless.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

ConfiguracaoHeadless ConfiguracaoHeadless::lerArgumentos(int argc, char* argv[]) {
    ConfiguracaoHeadless config;
    bool modoInformado = false, sementeInformada = false;
    for (int i = 1; i < argc; ++i) {
        const std::string argumento = argv[i];
        if (argumento == "--help" || argumento == "-h") {
            config.exibirAjuda = true;
            continue;
        }
        if (argumento != "--mode" && argumento != "--input" && argumento != "--seed")
            throw std::invalid_argument("Argumento desconhecido: " + argumento);
        if (i + 1 >= argc) throw std::invalid_argument("Argumento sem valor: " + argumento);
        const std::string valor = argv[++i];
        if (argumento == "--seed") {
            if (sementeInformada || valor.empty() || valor.find_first_not_of("0123456789") != std::string::npos)
                throw std::invalid_argument("Semente invalida ou repetida.");
            const auto numero = std::stoull(valor);
            if (numero > std::numeric_limits<std::uint32_t>::max())
                throw std::invalid_argument("Semente fora do intervalo.");
            config.semente = static_cast<std::uint32_t>(numero);
            sementeInformada = true;
        } else {
            if (modoInformado) throw std::invalid_argument("Utilize apenas um --mode ou --input.");
            modoInformado = true;
            if (argumento == "--input") {
                if (valor.empty()) throw std::invalid_argument("Arquivo de entrada vazio.");
                config.modo = ModoHeadless::Arquivo;
                config.arquivoEntrada = valor;
            } else if (valor == "season") config.modo = ModoHeadless::Temporada;
            else if (valor == "random") config.modo = ModoHeadless::Aleatorio;
            else throw std::invalid_argument("Modo desconhecido: " + valor);
        }
    }
    return config;
}
void ConfiguracaoHeadless::mostrarAjuda() {
    std::cout << "Mercedes F1 Manager - Headless\n"
              << "--mode season | --mode random | --input arquivo\n"
              << "--seed numero (padrao: 42)\n";
}
