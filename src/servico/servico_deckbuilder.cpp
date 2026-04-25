#include "servico_deckbuilder.h"

#include <QHash>

namespace servico {

namespace {
bool ehBasica(const dominio::DeckItem& it) {
    return it.subtipo_basic && it.supertipo == QStringLiteral("Energy");
}

// Soma das quantidades das cartas com o mesmo nome (case-sensitive).
// Regra do Pokémon TCG: máximo 4 cartas com mesmo nome no deck — set/número
// diferentes não contam como cartas diferentes para essa regra.
int totalPorNome(const dominio::Deck& deck, const QString& nome) {
    int total = 0;
    for (const auto& it : deck.itens)
        if (it.nome == nome) total += it.quantidade;
    return total;
}
} // anon

dominio::ResultadoAdicao ServicoDeckbuilder::tentarAdicionar(
    dominio::Deck& deck, const dominio::CartaPokemon& carta)
{
    const bool basica = carta.supertipo == QStringLiteral("Energy")
                     && carta.subtipos.contains(QStringLiteral("Basic"));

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
    novo.carta_id_api  = carta.id;
    novo.nome          = carta.nome;
    novo.set_ptcgo     = carta.colecao_ptcgo;
    novo.numero        = carta.numero;
    novo.supertipo     = carta.supertipo;
    novo.subtipo_basic = basica;
    novo.quantidade    = 1;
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

    // Agrupa por nome para validar a regra de "≤ 4 cartas com mesmo nome"
    // (set/numero diferentes não escapam o limite).
    QHash<QString, int> total_por_nome;
    QHash<QString, bool> nome_basica;       // nome → todas as cópias são básicas?
    for (const auto& it : deck.itens) {
        e.total += it.quantidade;
        total_por_nome[it.nome] += it.quantidade;
        // Se qualquer cópia desse nome for básica, considera o nome como
        // básico (na prática energia básica nunca aparece com mesmo nome
        // em forma não-básica, mas é defensivo).
        if (ehBasica(it)) nome_basica[it.nome] = true;
    }

    // Marca todos os items de um nome violador como acima do limite —
    // assim a UI pode destacar todas as linhas envolvidas, não só uma.
    for (const auto& it : deck.itens) {
        if (total_por_nome.value(it.nome) > 4 && !nome_basica.value(it.nome, false))
            e.items_acima_limite << it.carta_id_api;
    }

    e.completo = (e.total == deck.tamanho_alvo);
    e.valido   = e.completo && e.items_acima_limite.isEmpty();
    return e;
}

} // namespace servico
