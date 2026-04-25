#include "servico_deckbuilder.h"

namespace servico {

namespace {
bool ehBasica(const dominio::DeckItem& it) {
    return it.subtipo_basic && it.supertipo == QStringLiteral("Energy");
}
} // anon

dominio::ResultadoAdicao ServicoDeckbuilder::tentarAdicionar(
    dominio::Deck& deck, const dominio::CartaPokemon& carta)
{
    const bool basica = carta.supertipo == QStringLiteral("Energy")
                     && carta.subtipos.contains(QStringLiteral("Basic"));

    for (auto& it : deck.itens) {
        if (it.carta_id_api == carta.id) {
            if (it.quantidade >= 4 && !basica) return dominio::ResultadoAdicao::LimiteAtingido;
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
    for (const auto& it : deck.itens) {
        e.total += it.quantidade;
        if (it.quantidade > 4 && !ehBasica(it)) e.items_acima_limite << it.carta_id_api;
    }
    e.completo = (e.total == deck.tamanho_alvo);
    e.valido   = e.completo && e.items_acima_limite.isEmpty();
    return e;
}

} // namespace servico
