#include "dominio/filtros_client.h"
#include "dominio/criterios_busca.h"

namespace dominio::filtros_client {

namespace {

// Combina N predicados conforme operador (E exige todos, OU basta um).
template<typename Pred>
bool combinaSubtipos(const QStringList& alvos, OperadorLogico op, Pred pred)
{
    if (alvos.isEmpty()) return true;
    if (op == OperadorLogico::E) {
        for (const auto& a : alvos) if (!pred(a)) return false;
        return true;
    }
    for (const auto& a : alvos) if (pred(a)) return true;
    return false;
}

bool casaSubtipoPokemon(const CartaPokemon& c, const QString& alvo)
{
    if (c.supertipo != QStringLiteral("Pokémon")) return false;
    const QString& n = c.nome;
    const QString subs = c.subtipos.join(" ");

    if (alvo == "EX")
        return n.contains("-ex", Qt::CaseInsensitive)
            || n.contains(" ex", Qt::CaseInsensitive)
            || subs.contains("ex", Qt::CaseInsensitive);
    if (alvo == "Mega")
        return n.startsWith("M ", Qt::CaseSensitive)
            || subs.contains("Mega", Qt::CaseInsensitive);
    if (alvo == "GX")
        return n.contains("-GX", Qt::CaseInsensitive)
            || subs.contains("GX", Qt::CaseInsensitive);
    if (alvo == "V")
        return n.endsWith(" V", Qt::CaseSensitive)
            || n.contains(" VMAX",  Qt::CaseInsensitive)
            || n.contains(" VSTAR", Qt::CaseInsensitive)
            || subs.contains("VMAX", Qt::CaseInsensitive);
    if (alvo == "SinglePrize") {
        const bool multi =
            n.contains("-ex",   Qt::CaseInsensitive) ||
            n.contains(" ex",   Qt::CaseInsensitive) ||
            n.contains("-GX",   Qt::CaseInsensitive) ||
            n.endsWith(" V",    Qt::CaseSensitive)   ||
            n.contains(" VMAX", Qt::CaseInsensitive) ||
            n.contains(" VSTAR",Qt::CaseInsensitive) ||
            n.startsWith("M ",  Qt::CaseSensitive);
        return !multi;
    }
    return false;
}

bool passaPokemon(const CartaPokemon& c, const CriteriosBusca& cr)
{
    if (cr.subtipos_pokemon.isEmpty()) return true;
    // Trainer/Energy não têm mecânica de Pokémon — passam direto quando há
    // chips Pokémon ativos (mesmo comportamento atual de AbaPesquisa).
    if (c.supertipo != QStringLiteral("Pokémon")) return true;
    return combinaSubtipos(cr.subtipos_pokemon, cr.operador_subtipos,
        [&](const QString& alvo) { return casaSubtipoPokemon(c, alvo); });
}

bool passaTrainer(const CartaPokemon& c, const CriteriosBusca& cr)
{
    if (cr.subtipos_trainer.isEmpty()) return true;
    // Pokémon e Energy não são Trainer — não passam quando chips Trainer ativos.
    if (c.supertipo != QStringLiteral("Trainer")) return false;
    return combinaSubtipos(cr.subtipos_trainer, cr.operador_subtipos,
        [&](const QString& alvo) { return c.subtipos.contains(alvo, Qt::CaseInsensitive); });
}

bool passaEnergia(const CartaPokemon& c, const CriteriosBusca& cr)
{
    if (cr.subtipos_energia.isEmpty()) return true;
    if (c.supertipo != QStringLiteral("Energy")) return false;
    return combinaSubtipos(cr.subtipos_energia, cr.operador_subtipos,
        [&](const QString& alvo) { return c.subtipos.contains(alvo, Qt::CaseInsensitive); });
}

bool passaHabilidade(const CartaPokemon& c, const CriteriosBusca& cr)
{
    switch (cr.tem_habilidade) {
        case FiltroHabilidade::Qualquer: return true;
        case FiltroHabilidade::Tem:      return !c.habilidades.isEmpty();
        case FiltroHabilidade::NaoTem:   return  c.habilidades.isEmpty();
    }
    return true;
}

bool passaHp(const CartaPokemon& c, const CriteriosBusca& cr)
{
    if (cr.hp_valor == 0) return true;
    bool ok = false;
    const int hp = c.hp.toInt(&ok);
    if (!ok) return false;  // Trainer/Energy/sem HP — exclui quando filtro ativo.
    switch (cr.hp_operador) {
        case OperadorHp::MaiorOuIgual:    return hp >= cr.hp_valor;
        case OperadorHp::MenorOuIgual:    return hp <= cr.hp_valor;
        case OperadorHp::ExatamenteIgual: return hp == cr.hp_valor;
    }
    return true;
}

} // anon

QVector<CartaPokemon> aplicar(
    const QVector<CartaPokemon>& cartas,
    const CriteriosBusca& cr)
{
    if (cr.vazio()) return cartas;

    QVector<CartaPokemon> out;
    out.reserve(cartas.size());
    for (const auto& c : cartas) {
        if (!passaPokemon(c, cr))    continue;
        if (!passaTrainer(c, cr))    continue;
        if (!passaEnergia(c, cr))    continue;
        if (!passaHabilidade(c, cr)) continue;
        if (!passaHp(c, cr))         continue;
        out.append(c);
    }
    return out;
}

} // namespace dominio::filtros_client
