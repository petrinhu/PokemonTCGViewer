#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

// F26: Resolve o subtipo de um Trainer para o agrupamento detalhado do PDF.
// Retorna "Supporter" | "Item" | "Stadium" | "Tool" | "" (nenhum match).
// Normaliza "Pokémon Tool" → "Tool".
inline QString resolverSubtipoTrainer(const QStringList& subtipos) {
    for (const QString& sub : subtipos) {
        if (sub == QStringLiteral("Supporter") || sub == QStringLiteral("Item")
         || sub == QStringLiteral("Stadium")   || sub == QStringLiteral("Tool")
         || sub == QStringLiteral("Pokémon Tool")) {
            return (sub == QStringLiteral("Pokémon Tool"))
                 ? QStringLiteral("Tool") : sub;
        }
    }
    return {};
}

} // namespace dominio
