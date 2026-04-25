#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/deck_item.h"
#include "dominio/entidades/estado_validacao_deck.h"
#include "dominio/entidades/carta_pokemon.h"

namespace dominio {

enum class ResultadoAdicao {
    Ok,
    LimiteAtingido
};

class IServicoDeckbuilder {
public:
    virtual ~IServicoDeckbuilder() = default;

    virtual ResultadoAdicao  tentarAdicionar(Deck& deck, const CartaPokemon& carta) = 0;
    virtual void             remover(Deck& deck, const QString& carta_id_api) = 0;
    virtual EstadoValidacao  validar(const Deck& deck) const = 0;
};

} // namespace dominio
