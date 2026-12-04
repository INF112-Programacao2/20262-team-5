#include <SFML/Audio.hpp>
#include <SFML/System.hpp>
#include <iostream>

int main() {
    sf::Music musica;

    if (!musica.openFromFile("assets/audio/music/music1.mp3")) {
        std::cerr << "Erro ao carregar a musica.\n";
        return 1;
    }

    musica.setVolume(80.f);
    musica.play();

    std::cout << "Reproduzindo musica...\n";

    while (musica.getStatus() == sf::SoundSource::Status::Playing) {
        sf::sleep(sf::milliseconds(100));
    }

    return 0;
}
