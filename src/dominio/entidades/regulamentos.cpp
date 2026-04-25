#include "regulamentos.h"

namespace dominio {

const QSet<QString>& regMarksParaFormato(FormatoLegal f) {
    static const QSet<QString> kSemFiltro = {};
    switch (f) {
        case FormatoLegal::Standard:  return REG_MARKS_STANDARD_2026;
        case FormatoLegal::Expanded:  return REG_MARKS_EXPANDED;
        case FormatoLegal::SemFiltro: return kSemFiltro;
    }
    return kSemFiltro;
}

const QSet<QString>& bansParaFormato(FormatoLegal f) {
    static const QSet<QString> kVazio = {};
    switch (f) {
        case FormatoLegal::Standard:  return BANS_STANDARD_2026;
        case FormatoLegal::Expanded:  return kVazio;
        case FormatoLegal::SemFiltro: return kVazio;
    }
    return kVazio;
}

QString detectarFormato(const Deck& deck) {
    const auto& standard = REG_MARKS_STANDARD_2026;
    const auto& expanded = REG_MARKS_EXPANDED;

    bool tem_indeterminado = false;
    bool tem_fora_standard = false;
    bool tem_fora_expanded = false;

    for (const DeckItem& it : deck.itens) {
        // Energia básica é universal: não bloqueia formato.
        if (it.supertipo == QStringLiteral("Energy") && it.subtipo_basic) continue;

        const QString& m = it.regulation_mark;
        if (m.isEmpty()) {
            tem_indeterminado = true;
            continue;
        }
        if (!standard.contains(m)) tem_fora_standard = true;
        if (!expanded.contains(m)) tem_fora_expanded = true;
    }

    if (tem_indeterminado) return QStringLiteral("Indeterminado");
    if (tem_fora_expanded) return QStringLiteral("Sem rotação");
    if (tem_fora_standard) return QStringLiteral("Expanded");
    return QStringLiteral("Standard");
}

} // namespace dominio
