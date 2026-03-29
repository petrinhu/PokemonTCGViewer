#pragma once

#include <QString>

namespace dominio {

struct Habilidade {
    QString tipo;       // "Ability", "VSTAR Power", "Poke-Body", "Poke-Power"
    QString nome;
    QString descricao;
};

} // namespace dominio
