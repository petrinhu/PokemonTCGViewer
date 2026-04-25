#pragma once

#include <QString>

namespace dominio {

// Reduz o nome de uma carta à sua forma canônica para a regra de 4 do Pokémon TCG.
//
// REGRA OFICIAL (twm_rulebook_br + Bulbapedia + comunidade):
// "You may have up to four cards with the same name in your deck. Cards such
// as Pokémon-EX, Pokémon ex, Pokémon V, Pokémon VMAX, Pokémon GX, Pokémon
// BREAK e Mega Pokémon contam como cartas com nomes diferentes."
//
// Exemplo: você pode ter 4 Greninja + 4 Greninja-EX + 4 Ash-Greninja-EX no
// mesmo deck (12 cartas, todas legais — cada nome literal tem seu slot de 4).
//
// Portanto a canonização aqui é apenas trim de espaços. Nomes diferentes na
// impressão da carta são SEMPRE tratados como cartas diferentes.
//
// Exceção (já tratada fora deste helper): Energias básicas não têm limite.
inline QString nomeCanonico(const QString& nome) {
    return nome.trimmed();
}

} // namespace dominio
