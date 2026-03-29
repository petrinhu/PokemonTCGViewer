#pragma once

#include <QString>
#include <QDateTime>

namespace dominio {

struct ResultadoCompetitivo {
    QString   id_torneio;
    QString   nome_torneio;
    QDateTime data;
    bool      online{false};

    QString   jogador;           // username/ID único
    QString   nome_jogador;
    QString   pais;              // ISO alpha-2

    int       colocacao{0};
    int       vitorias{0};
    int       derrotas{0};
    int       empates{0};
    int       round_desistencia{-1}; // -1 = não desistiu

    QString   deck_id;
    QString   deck_nome;
    QStringList deck_icones;    // nomes dos pokémon ícone do deck
};

} // namespace dominio
