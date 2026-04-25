#include "servico_deckbuilder.h"

#include <QHash>
#include <QStringList>

namespace servico {

namespace {
bool ehBasica(const dominio::DeckItem& it) {
    return it.subtipo_basic && it.supertipo == QStringLiteral("Energy");
}

// Reduz o nome ao "base name" para a regra de 4 do Pokémon TCG.
// Pokémon V, VMAX, VSTAR, V-UNION, ex, EX, GX, BREAK e formas Mega são
// considerados o mesmo nome do Pokémon original (ex.: "Dragapult ex",
// "Dragapult VMAX" e "Dragapult" todos compartilham o slot de 4).
// Trainers e Energy mantêm o nome inalterado (já são únicos).
QString nomeCanonico(const QString& nome) {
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
    // Sufixos secundários como "-" sobrando de TAG TEAM ("Magikarp & Wailord-GX" → "Magikarp & Wailord-")
    while (n.endsWith('-') || n.endsWith(' ')) n.chop(1);
    return n;
}

// Soma das quantidades das cartas que canonizam para o mesmo nome.
int totalPorNome(const dominio::Deck& deck, const QString& nome) {
    const QString alvo = nomeCanonico(nome);
    int total = 0;
    for (const auto& it : deck.itens)
        if (nomeCanonico(it.nome) == alvo) total += it.quantidade;
    return total;
}
} // anon

dominio::ResultadoAdicao ServicoDeckbuilder::tentarAdicionar(
    dominio::Deck& deck, const dominio::CartaPokemon& carta)
{
    const bool basica = carta.supertipo == QStringLiteral("Energy")
                     && carta.subtipos.contains(QStringLiteral("Basic"));
    const bool ace_spec = carta.subtipos.contains(QStringLiteral("ACE SPEC"));

    // F25.3: limite de 1 ACE SPEC por deck somando TODAS as ACE SPEC,
    // independente do nome (ex.: Maximum Belt + Hero's Cape também viola).
    if (ace_spec) {
        for (const auto& it : deck.itens)
            if (it.subtipo_ace_spec)
                return dominio::ResultadoAdicao::LimiteAceSpecAtingido;
    }

    // Limite de 4 por NOME (não por set/numero). Energia básica isenta.
    if (!basica && totalPorNome(deck, carta.nome) >= 4)
        return dominio::ResultadoAdicao::LimiteAtingido;

    for (auto& it : deck.itens) {
        if (it.carta_id_api == carta.id) {
            it.quantidade += 1;
            return dominio::ResultadoAdicao::Ok;
        }
    }
    dominio::DeckItem novo;
    novo.carta_id_api     = carta.id;
    novo.nome             = carta.nome;
    novo.set_ptcgo        = carta.colecao_ptcgo;
    novo.numero           = carta.numero;
    novo.supertipo        = carta.supertipo;
    novo.subtipo_basic    = basica;
    novo.subtipo_ace_spec = ace_spec;
    novo.regulation_mark  = carta.regulation_mark;

    // F26: capturar subtipo do Trainer (Supporter/Item/Stadium/Tool) para
    // permitir agrupamento detalhado no PDF.
    if (carta.supertipo == QStringLiteral("Trainer")) {
        for (const QString& sub : carta.subtipos) {
            if (sub == QStringLiteral("Supporter") || sub == QStringLiteral("Item")
             || sub == QStringLiteral("Stadium")   || sub == QStringLiteral("Tool")
             || sub == QStringLiteral("Pokémon Tool")) {
                novo.subtipo_trainer = (sub == QStringLiteral("Pokémon Tool"))
                                     ? QStringLiteral("Tool") : sub;
                break;
            }
        }
    }

    novo.quantidade       = 1;
    deck.itens.append(novo);
    return dominio::ResultadoAdicao::Ok;
}

void ServicoDeckbuilder::remover(dominio::Deck& deck, const QString& carta_id_api)
{
    for (int i = 0; i < deck.itens.size(); ++i) {
        if (deck.itens[i].carta_id_api == carta_id_api) {
            if (--deck.itens[i].quantidade <= 0) deck.itens.removeAt(i);
            return;
        }
    }
}

dominio::EstadoValidacao ServicoDeckbuilder::validar(const dominio::Deck& deck) const
{
    dominio::EstadoValidacao e;

    // Agrupa pelo nome canônico para validar a regra de "≤ 4 cartas com mesmo
    // nome". Mecânicas (ex/V/VMAX/VSTAR/GX/BREAK/Mega) são aliases do mesmo
    // Pokémon — ver nomeCanonico().
    QHash<QString, int>  total_por_nome;
    QHash<QString, bool> nome_basica;
    int total_ace_spec = 0;
    for (const auto& it : deck.itens) {
        e.total += it.quantidade;
        const QString chave = nomeCanonico(it.nome);
        total_por_nome[chave] += it.quantidade;
        if (ehBasica(it)) nome_basica[chave] = true;
        if (it.subtipo_ace_spec) total_ace_spec += it.quantidade;
    }

    // Marca todos os items de um nome violador como acima do limite —
    // assim a UI pode destacar todas as linhas envolvidas. Também acumula
    // os nomes canônicos violadores em ordem estável para exibição.
    for (auto it = total_por_nome.constBegin(); it != total_por_nome.constEnd(); ++it) {
        if (it.value() > 4 && !nome_basica.value(it.key(), false))
            e.nomes_acima_limite << it.key();
    }
    e.nomes_acima_limite.sort();
    for (const auto& it : deck.itens) {
        const QString chave = nomeCanonico(it.nome);
        if (e.nomes_acima_limite.contains(chave))
            e.items_acima_limite << it.carta_id_api;
    }

    // F25.3: regra ACE SPEC. Marca TODOS os items ACE SPEC quando há violação,
    // para que a UI destaque cada linha envolvida (idêntico à semântica do
    // limite de 4). `subtipo_ace_spec` é snapshot persistido em DeckItem.
    e.violou_limite_ace_spec = (total_ace_spec > 1);
    if (e.violou_limite_ace_spec) {
        for (const auto& it : deck.itens) {
            if (it.subtipo_ace_spec && !e.items_acima_limite.contains(it.carta_id_api))
                e.items_acima_limite << it.carta_id_api;
        }
    }

    e.completo = (e.total == deck.tamanho_alvo);
    e.valido   = e.completo
              && e.items_acima_limite.isEmpty()
              && !e.violou_limite_ace_spec;
    return e;
}

} // namespace servico
