#pragma once

#include "ataque.h"
#include "fraqueza.h"
#include "habilidade.h"
#include "resistencia.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace dominio {

struct CartaPokemon {
    // Identificação
    QString     id;
    QString     nome;
    QString     numero;          // ex: "025"
    QString     numero_impresso; // ex: "025/078"
    int         total_colecao{0};

    // Classificação
    QString     supertipo;       // Pokemon, Trainer, Energy
    QStringList subtipos;        // Basic, EX, Mega, GX, V, VMAX...
    QStringList tipos;           // Fire, Water, Grass...
    QString     raridade;
    QString     colecao_id;
    QString     colecao_nome;
    QString     colecao_ptcgo;  // código PTCG/Limitless — ex: "TWM", "OBF", "ASC"

    // Estatísticas
    QString     hp;
    QVector<Habilidade>  habilidades;
    QVector<Ataque>      ataques;
    QVector<Fraqueza>    fraquezas;
    QVector<Resistencia> resistencias;
    QStringList custo_recuo;
    int         custo_recuo_convertido{0};

    // Texto de regras / efeito da carta — preenchido principalmente em
    // cartas Trainer (Item, Supporter, Tool) e em regras especiais de
    // Pokémon ex/V/GX. Cada string é um parágrafo de regra.
    QStringList regras;

    // Arte e metadados
    QString     url_imagem_pequena;
    QString     url_imagem_grande;
    QString     artista;
    QString     idioma;

    // Fonte dos dados
    QString     regulation_mark; // ex: "G", "H", "I" (vazio = desconhecido)
    QString     fonte_api; // "tcgdex" ou "scrydex"
};

} // namespace dominio
