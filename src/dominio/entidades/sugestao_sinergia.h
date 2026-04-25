#pragma once

#include "carta_pokemon.h"

namespace dominio {

struct SugestaoSinergia {
    CartaPokemon carta;
    double       score{0.0};         // 0-1, ponderado por colocação
    double       freq_decks{0.0};    // 0-1, % decks-amostra que a contêm
    double       copias_medio{0.0};  // ex: 3.2
};

} // namespace dominio
