
#ifndef STAFF_INICIAL_HPP
#define STAFF_INICIAL_HPP

#include "equipe.hpp"

// Os valores representam personagens ficticios da carreira.
inline void cadastrarStaffInicial(Equipe& equipe) {
    equipe.cadastrarFuncionario(
        std::make_unique<Engenheiro>(
            "Kelvyn Caetano", "F1", 25,
            Contrato(24, 35000, 100000),
            10, "Engenheiro-chefe"
        )
    );

    equipe.cadastrarFuncionario(
        std::make_unique<Mecanico>(
            "Pedro Henrique", "F2", 25,
            Contrato(24, 25000, 75000),
            10, 85
        )
    );

    equipe.cadastrarFuncionario(
        std::make_unique<Estrategista>(
            "Pedro Silva", "F3", 25,
            Contrato(24, 30000, 90000),
            10, 10
        )
    );

    equipe.cadastrarFuncionario(
        std::make_unique<Engenheiro>(
            "Gabriel Drummond", "F4", 25,
            Contrato(24, 35000, 100000),
            10, "Diretor tecnico"
        )
    );
}

inline std::string cargoStaff(
    const Funcionario& funcionario
) {
    if (const auto* engenheiro =
        dynamic_cast<const Engenheiro*>(&funcionario)) {

        const auto& especialidade =
            engenheiro->getEspecialidade();

        if (especialidade == "Engenheiro-chefe" ||
            especialidade == "Diretor tecnico") {

            return especialidade;
        }
    }

    // O cargo base permanece Mecanico
    // para manter a persistencia existente.
    if (funcionario.getId() == "F2" &&
        funcionario.getNome() == "Pedro Henrique" &&
        dynamic_cast<const Mecanico*>(&funcionario)) {

        return "Mecanico-chefe";
    }

    return funcionario.getCargo();
}

#endif
