#include "servico_deckbuilder.h"

#include "dominio/entidades/normalizador_nome_canonico.h"
#include "dominio/entidades/normalizador_subtipo_trainer.h"

#include <QHash>
#include <QStringList>

#include <algorithm>

namespace servico {

namespace {
bool ehBasica(const dominio::DeckItem& it) {
    return it.subtipo_basic && it.supertipo == QStringLiteral("Energy");
}

// Soma das quantidades das cartas que canonizam para o mesmo nome.
int totalPorNome(const dominio::Deck& deck, const QString& nome) {
    const QString alvo = dominio::nomeCanonico(nome);
    int total = 0;
    for (const auto& it : deck.itens)
        if (dominio::nomeCanonico(it.nome) == alvo) total += it.quantidade;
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
        novo.subtipo_trainer = dominio::resolverSubtipoTrainer(carta.subtipos);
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

void ServicoDeckbuilder::removerEmLote(dominio::Deck& deck,
                                        const QStringList& carta_ids_api)
{
    if (carta_ids_api.isEmpty()) return;
    // Remove o item INTEIRO (não decrementa) para cada id presente. Itens cujo
    // pivot estava marcado também são limpos da lista de pivots do deck para
    // não deixar referência fantasma.
    deck.itens.erase(
        std::remove_if(deck.itens.begin(), deck.itens.end(),
            [&carta_ids_api](const dominio::DeckItem& it) {
                return carta_ids_api.contains(it.carta_id_api);
            }),
        deck.itens.end());
    for (const auto& id : carta_ids_api) deck.pivots.removeAll(id);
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
        const QString chave = dominio::nomeCanonico(it.nome);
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
        const QString chave = dominio::nomeCanonico(it.nome);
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
