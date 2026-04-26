#pragma once

#include "dominio/entidades/carta_pokemon.h"

#include <QVector>

namespace dominio {

struct CriteriosBusca;

namespace filtros_client {

// Aplica os predicados client-side de CriteriosBusca sobre a lista.
// Predicados que vivem aqui são os que não foram traduzidos para Lucene
// no servidor (subtipos Pokémon/Trainer/Energia, HP range, tem habilidade).
[[nodiscard]] QVector<CartaPokemon> aplicar(
    const QVector<CartaPokemon>& cartas,
    const CriteriosBusca& criterios);

} // namespace filtros_client
} // namespace dominio
