
#ifndef GERENCIADOR_TEXTURAS_HPP
#define GERENCIADOR_TEXTURAS_HPP

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>

class GerenciadorTexturas {
private:
    std::unordered_map<
        std::string,
        std::unique_ptr<sf::Texture>
    > texturas;

    std::filesystem::path pastaAssets;

public:
    explicit GerenciadorTexturas(
        const std::string& pasta = "assets"
    ) : pastaAssets(pasta) {}

    const sf::Texture* carregar(
        const std::string& caminho
    ) {
        auto existente = texturas.find(caminho);

        if (existente != texturas.end()) {
            return existente->second.get();
        }

        auto textura = std::make_unique<sf::Texture>();

        auto arquivo = pastaAssets / caminho;

        if (!std::filesystem::exists(arquivo)) {
            std::cerr << "Imagem nao encontrada: "
                      << arquivo << '\n';
            return nullptr;
        }

        if (!textura->loadFromFile(arquivo)) {
            std::cerr << "Erro ao carregar: "
                      << arquivo << '\n';
            return nullptr;
        }

        textura->setSmooth(true);

        auto* referencia = textura.get();

        texturas.emplace(caminho, std::move(textura));

        return referencia;
    }

    const sf::Texture* piloto(
        const std::string& codigo
    ) {
        return carregar("drivers/" + codigo + ".png");
    }

    const sf::Texture* equipe(
        const std::string& nome
    ) {
        return carregar("teams/" + nome + ".png");
    }

    const sf::Texture* silhueta(
        const std::string& nome
    ) {
        return carregar("silhouettes/" + nome + ".png");
    }

    const sf::Texture* bandeira(
        const std::string& pais
    ) {
        return carregar("flags/round/" + pais + ".png");
    }

    const sf::Texture* circuito(
        const std::string& caminho
    ) {
        return carregar("circuits/" + caminho + ".png");
    }

    const sf::Texture* icone(
        const std::string& nome
    ) {
        return carregar("icons/nav/" + nome + ".png");
    }

    const sf::Texture* fundo(
        const std::string& caminho
    ) {
        return carregar("backgrounds/" + caminho);
    }

    std::size_t quantidadeTexturas() const {
        return texturas.size();
    }

    void limpar() {
        texturas.clear();
    }
};

#endif
