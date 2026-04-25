#pragma once

#include <QString>

namespace dominio {

// Snapshot de uma carta dentro de um deck. Os campos `nome`, `set_ptcgo`,
// `numero`, `supertipo` e `subtipo_basic` são preenchidos no momento da
// adição e ficam preservados mesmo se o cache de cartas for limpo.
// Permite exportar PTCGL offline.
struct DeckItem {
    QString carta_id_api;      // ex: "sv1-25"
    QString nome;              // snapshot
    QString set_ptcgo;         // snapshot, ex: "PAL"
    QString numero;            // snapshot, ex: "191"
    QString supertipo;         // "Pokémon" | "Trainer" | "Energy"
    bool    subtipo_basic{false};
    bool    subtipo_ace_spec{false}; // F25.3: limite de 1 por deck
    int     quantidade{0};
};

} // namespace dominio
