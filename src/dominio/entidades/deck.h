#pragma once

#include "deck_item.h"

#include <QString>
#include <QVector>

namespace dominio {

struct Deck {
    QString           id;
    QString           nome;
    qint64            criado_em{0};
    qint64            atualizado_em{0};
    QVector<DeckItem> itens;
};

} // namespace dominio
