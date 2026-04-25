#pragma once

#include "deck_item.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace dominio {

struct Deck {
    QString           id;
    QString           nome;
    qint64            criado_em{0};
    qint64            atualizado_em{0};
    int               tamanho_alvo{60};
    QStringList       pivots;             // F25.1: carta_id_api das cartas marcadas como pivot
    QString           jogador;            // F26: nome do jogador para o cabeçalho do PDF
    QVector<DeckItem> itens;
};

} // namespace dominio
