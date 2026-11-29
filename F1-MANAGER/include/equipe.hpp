
#ifndef EQUIPE_HPP
#define EQUIPE_HPP

#include "piloto.hpp"
#include "funcionario.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

// Classe abstrata: cada tipo de equipe define o proprio calculo de forca.
class Equipe {
private:
    std::string _nome;

    // unique_ptr preserva o endereco dos objetos ao expandir os vetores.
    // Corridas podem manter ponteiros para pilotos inscritos.
    std::vector<std::unique_ptr<Piloto>> _pilotos;
    std::vector<std::unique_ptr<Funcionario>> _funcionarios;

protected:
    // Base de desempenho compartilhada pelas equipes derivadas.
    double calcularForcaPilotos() const;

    // Somente engenheiros contribuem para o bonus das melhorias.
    double calcularImpactoEngenheiros() const;

    // Considera apenas mecanicos no bonus de manutencao.
    double calcularImpactoMecanicos() const;

public:
    explicit Equipe(std::string nome);
    virtual ~Equipe() = default;

    // A equipe possui os pilotos e funcionarios; copias sao proibidas.
    Equipe(const Equipe&) = delete;
    Equipe& operator=(const Equipe&) = delete;

    const std::string& getNome() const;

    std::size_t quantidadePilotos() const;
    std::size_t quantidadeFuncionarios() const;

    // Devolve ponteiros nao-donos; a equipe continua responsavel pela vida dos pilotos.
    std::vector<Piloto*> listarPilotos() {
        std::vector<Piloto*> lista;
        lista.reserve(_pilotos.size());

        for (const auto& piloto : _pilotos) {
            lista.push_back(piloto.get());
        }

        return lista;
    }

    std::vector<const Piloto*> listarPilotos() const {
        std::vector<const Piloto*> lista;
        lista.reserve(_pilotos.size());

        for (const auto& piloto : _pilotos) {
            lista.push_back(piloto.get());
        }

        return lista;
    }

    // Consulta sem transferir a propriedade dos funcionarios.
    std::vector<const Funcionario*> listarFuncionarios() const {
        std::vector<const Funcionario*> lista;
        lista.reserve(_funcionarios.size());
        for (const auto& funcionario : _funcionarios) {
            lista.push_back(funcionario.get());
        }
        return lista;
    }

    // Gerenciamento de pilotos.
    void cadastrarPiloto(Piloto piloto);

    Piloto* buscarPiloto(const std::string& id);

    const Piloto* buscarPiloto(
        const std::string& id
    ) const;

    // A remocao deve ocorrer apenas quando nao houver referencias externas.
    void removerPiloto(const std::string& id);

    // A equipe assume a propriedade do funcionario contratado.
    void cadastrarFuncionario(
        std::unique_ptr<Funcionario> funcionario
    );

    Funcionario* buscarFuncionario(
        const std::string& id
    );

    const Funcionario* buscarFuncionario(
        const std::string& id
    ) const;

    void removerFuncionario(
        const std::string& id
    );

    // Inclui os salarios de pilotos e funcionarios.
    double folhaSalarialMensal() const;

    // Soma os impactos individuais; o efeito nas corridas sera integrado depois.
    double calcularImpactoFuncionarios() const;

    // Bonus de ritmo para uma etapa, baseado em estrategistas e chefe de equipe.
    double calcularBonusEstrategia() const;

    void encerrarTemporada();

    virtual double calcularForcaEquipe() const = 0;
};

#endif
