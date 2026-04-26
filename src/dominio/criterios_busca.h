#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

enum class FiltroHabilidade { Qualquer, Tem, NaoTem };

// F34.1 — versão minimalista. Campos avançados (rotação, HP, sets,
// raridade, tipos elementais) chegam em F34.2.
struct CriteriosBusca {
    QString          nome;
    QStringList      subtipos_pokemon;   // EX, Mega, GX, V, VMAX, VSTAR, SinglePrize
    QStringList      subtipos_trainer;   // Item, Supporter, Stadium, Tool, ACE SPEC
    QStringList      subtipos_energia;   // Basic, Special
    FiltroHabilidade tem_habilidade{FiltroHabilidade::Qualquer};

    [[nodiscard]] bool vazio() const noexcept;
};

} // namespace dominio
