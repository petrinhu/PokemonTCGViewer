#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

// Reduz o nome de uma carta ao "base name" para a regra de 4 do Pokémon TCG.
// Pokémon V, VMAX, VSTAR, V-UNION, ex, EX, GX, BREAK e formas Mega são
// considerados o mesmo nome do Pokémon original (ex.: "Dragapult ex",
// "Dragapult VMAX" e "Dragapult" todos compartilham o slot de 4).
// Trainers e Energy mantêm o nome inalterado (já são únicos).
inline QString nomeCanonico(const QString& nome) {
    QString n = nome.trimmed();

    // Sufixos de mecânica do mais específico para o mais genérico.
    static const QStringList sufixos = {
        QStringLiteral(" V-UNION"), QStringLiteral(" VUNION"),
        QStringLiteral(" VSTAR"),   QStringLiteral(" VMAX"),
        QStringLiteral(" BREAK"),
        QStringLiteral(" ex"),      QStringLiteral(" EX"),
        QStringLiteral(" GX"),      QStringLiteral("-GX"),
        QStringLiteral("-EX"),      QStringLiteral(" V"),
        QStringLiteral(" LV.X"),
    };
    for (const auto& s : sufixos) {
        if (n.endsWith(s)) { n.chop(s.size()); break; }
    }
    // Mega clássico: "M Charizard" → "Charizard"
    if (n.startsWith(QStringLiteral("M ")) && n.size() > 2 && n.at(2).isUpper())
        n = n.mid(2);
    // Sufixos secundários (TAG TEAM "Magikarp & Wailord-GX" → "Magikarp & Wailord")
    while (n.endsWith('-') || n.endsWith(' ')) n.chop(1);
    return n;
}

} // namespace dominio
