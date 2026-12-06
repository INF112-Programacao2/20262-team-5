
#include "../include/Contrato.hpp"
#include <stdexcept>

// Construtor
Contrato::Contrato(int duracao, double salario, double rescisao) {
    setDuracao(duracao);
    setSalario(salario);
    setRescisao(rescisao);
}

// Calcula o custo total do contrato.
double Contrato::custoTotal() const {
    return _salario * _duracao;
}

// Getters
int Contrato::getDuracao() const {
    return _duracao;
}

double Contrato::getSalario() const {
    return _salario;
}

double Contrato::getRescisao() const {
    return _rescisao;
}

// Setters
// Tratamento de exceções via stdexcept, lançando "invalid_argument" em caso de erro
void Contrato::setDuracao(int duracao) {
    if (duracao <= 0) {
        throw std::invalid_argument(
            "A duracao do contrato deve ser maior que zero."
        );
    }

    _duracao = duracao;
}

void Contrato::setSalario(double salario) {
    if (salario <= 0) {
        throw std::invalid_argument(
            "O salario do contrato deve ser maior que zero."
        );
    }

    _salario = salario;
}

void Contrato::setRescisao(double rescisao) {
    if (rescisao < 0) {
        throw std::invalid_argument(
            "A multa de rescisao nao pode ser negativa."
        );
    }

    _rescisao = rescisao;
}
