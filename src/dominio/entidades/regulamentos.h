#pragma once

#include "formato_legal.h"
#include "deck.h"

#include <QSet>
#include <QString>

namespace dominio {

inline const QSet<QString> REG_MARKS_STANDARD_2026 = { "G", "H", "I" };
inline const QSet<QString> REG_MARKS_EXPANDED      = { "B", "C", "D", "E", "F", "G", "H", "I" };
inline const QSet<QString> BANS_STANDARD_2026      = {}; // preencher conforme bans oficiais

const QSet<QString>& regMarksParaFormato(FormatoLegal f);
const QSet<QString>& bansParaFormato(FormatoLegal f);
QString detectarFormato(const Deck& deck);

} // namespace dominio
