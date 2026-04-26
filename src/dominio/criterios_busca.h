#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

enum class FiltroHabilidade { Qualquer, Tem, NaoTem };

enum class OperadorHp { MaiorOuIgual, MenorOuIgual, ExatamenteIgual };

enum class FormatoRotacao { StandardAtual, Expandido, SemLimites, Personalizado };

// Combinação lógica dos chips de subtipo (Pokémon/Trainer/Energia).
// OU: card passa se MATCHA QUALQUER um dos chips selecionados (default,
// busca ampla). E: card precisa MATCHAR TODOS os chips selecionados
// (busca restritiva — útil para "Tool E ACE SPEC", "Stage 1 E ex").
enum class OperadorLogico { OU, E };

struct CriteriosBusca {
    QString          nome;
    QStringList      supertipos;          // Pokémon, Trainer, Energy
    QStringList      subtipos_pokemon;    // EX, Mega, GX, V, VMAX, VSTAR, SinglePrize
    QStringList      subtipos_trainer;    // Item, Supporter, Stadium, Tool, ACE SPEC
    QStringList      subtipos_energia;    // Basic, Special
    OperadorLogico   operador_subtipos{OperadorLogico::OU};
    QStringList      tipos_elementais;    // Fire, Water, Grass, ...
    FormatoRotacao   formato{FormatoRotacao::StandardAtual};
    QStringList      marcas_regulacao;    // injetada pelo caller (Standard/Expandido)
                                          // ou marcada manualmente (Personalizado).
    OperadorHp       hp_operador{OperadorHp::MaiorOuIgual};
    int              hp_valor{0};         // 0 = ignorar HP
    QStringList      sets;                // ids de coleções
    QStringList      raridades;
    FiltroHabilidade tem_habilidade{FiltroHabilidade::Qualquer};

    [[nodiscard]] bool vazio() const noexcept;
};

} // namespace dominio
