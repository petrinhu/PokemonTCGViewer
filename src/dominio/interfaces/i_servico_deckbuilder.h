#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QStringList>


namespace dominio {

enum class ResultadoAdicao {
    Ok,
    LimiteAtingido,        // 4 cartas com mesmo nome canônico
    LimiteAceSpecAtingido  // F25.3: deck já contém 1 ACE SPEC
};

class IServicoDeckbuilder {
public:
    virtual ~IServicoDeckbuilder() = default;

    virtual ResultadoAdicao  tentarAdicionar(Deck& deck, const CartaPokemon& carta) = 0;
    virtual void             remover(Deck& deck, const QString& carta_id_api) = 0;
    // F38: remove em lote os itens cujo carta_id_api esteja na lista, em uma
    // única passagem (não decrementa quantidade — apaga a linha inteira).
    virtual void             removerEmLote(Deck& deck, const QStringList& carta_ids_api) = 0;
    virtual EstadoValidacao  validar(const Deck& deck) const = 0;
};

} // namespace dominio
