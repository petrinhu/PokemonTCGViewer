#pragma once

#include "dominio/entidades/deck.h"

#include <QByteArray>

namespace infraestrutura {

// Função pura. Recebe HTML do /decks/list/{id} do Limitless,
// extrai título e itens. Não faz I/O.
dominio::Deck parsearDecklistLimitless(const QByteArray& html);

} // namespace infraestrutura
