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

} // namespace dominio
