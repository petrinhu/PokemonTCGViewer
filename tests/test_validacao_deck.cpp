#include "servico/servico_deckbuilder.h"
#include "dominio/entidades/deck.h"
#include "dominio/entidades/deck_item.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QTest>
#include <QObject>

namespace {
dominio::DeckItem item(const QString& id, const QString& nome, int qtd,
                       const QString& supertipo = "Pokémon", bool basica = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = "PAL"; i.numero = "1";
    i.supertipo = supertipo; i.subtipo_basic = basica; i.quantidade = qtd;
    return i;
}
dominio::Deck deckCom(std::initializer_list<dominio::DeckItem> itens) {
    dominio::Deck d; d.id = "t"; d.nome = "Teste";
    for (const auto& it : itens) d.itens.append(it);
    return d;
}
} // anon

class TestValidacaoDeck : public QObject {
    Q_OBJECT
private slots:
    void deckVazio_validar_retornaIncompleto();
    void cincoCopiasDeNaoBasica_violaLimiteDe4();
    void dezCopiasDeEnergiaBasica_naoViolaRegraDe4();
    void sessentaCartasExatas_retornaCompletoEValido();
    void cinquentaEOitoCartas_retornaIncompleto();
    void tamanhoAlvo40_quarentaCartas_retornaCompleto();
    void tamanhoAlvo40_sessentaCartas_retornaIncompleto();
    void mesmoNomeEmSetsDiferentes_violaLimiteDe4();
    void tentarAdicionarMesmoNomeEmSetDiferente_recusaApos4();
    void mecanicasDoMesmoPokemon_naoCompartilhamLimiteDe4();
    void tentarAdicionarPokemonExEm4VMAX_aceita();

    // F25.3 — Regra ACE SPEC (limite de 1 por deck)
    void tentarAdicionarPrimeiraAceSpec_retornaOk();
    void tentarAdicionarSegundaAceSpec_retornaLimiteAceSpecAtingido();
    void deckComUmaAceSpec_naoViolaLimite();
    void deckComDuasAceSpec_marcaViolacao();
    void trainerNaoAceSpec_naoContaParaLimiteAceSpec();

    // F26 — snapshot de subtipo_trainer e regulation_mark
    void tentarAdicionarTrainerSupporter_populaSubtipoTrainer();
    void tentarAdicionarComRegulationMark_populaSnapshot();

    // F38 — remoção em lote
    void removerEmLote_removeItensInteirosNaoDecrementaQuantidade();
    void removerEmLote_idsInexistentesIgnoradosSemErro();
    void removerEmLote_listaVazia_naoMudaDeck();
    void removerEmLote_limpaPivotsCorrespondentes();
};

void TestValidacaoDeck::deckVazio_validar_retornaIncompleto() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({}));
    QCOMPARE(e.total, 0);
    QVERIFY(!e.completo); QVERIFY(!e.valido);
}

void TestValidacaoDeck::cincoCopiasDeNaoBasica_violaLimiteDe4() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({ item("p1", "Pikachu", 5) }));
    QVERIFY(e.items_acima_limite.contains("p1"));
    QVERIFY(!e.valido);
}

void TestValidacaoDeck::dezCopiasDeEnergiaBasica_naoViolaRegraDe4() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({
        item("e1", "Lightning Energy", 10, "Energy", true) }));
    QVERIFY(e.items_acima_limite.isEmpty());
}

void TestValidacaoDeck::sessentaCartasExatas_retornaCompletoEValido() {
    servico::ServicoDeckbuilder s;
    const auto d = deckCom({
        item("p1", "Pikachu", 4), item("p2", "Mew", 4), item("p3", "Iron", 4),
        item("p4", "Rotom", 4),
        item("t1", "Iono", 4, "Trainer"), item("t2", "Boss", 4, "Trainer"),
        item("t3", "Pesq", 4, "Trainer"), item("t4", "Ultra", 4, "Trainer"),
        item("t5", "Nest", 4, "Trainer"), item("t6", "Switch", 4, "Trainer"),
        item("t7", "Tool", 4, "Trainer"),
        item("e1", "Lightning Energy", 16, "Energy", true),
    });
    const auto e = s.validar(d);
    QCOMPARE(e.total, 60); QVERIFY(e.completo); QVERIFY(e.valido);
}

void TestValidacaoDeck::cinquentaEOitoCartas_retornaIncompleto() {
    servico::ServicoDeckbuilder s;
    const auto d = deckCom({ item("p1", "Pi", 4), item("e1", "L", 54, "Energy", true) });
    const auto e = s.validar(d);
    QCOMPARE(e.total, 58); QVERIFY(!e.completo);
}

void TestValidacaoDeck::tamanhoAlvo40_quarentaCartas_retornaCompleto() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({
        item("p1", "Eevee", 4), item("p2", "Pikachu", 4), item("p3", "Mew", 4),
        item("p4", "Jolteon", 4), item("t1", "Iono", 4, "Trainer"),
        item("t2", "Boss", 4, "Trainer"), item("t3", "Nest", 4, "Trainer"),
        item("e1", "Lightning Energy", 12, "Energy", true),
    });
    d.tamanho_alvo = 40;
    const auto e = s.validar(d);
    QCOMPARE(e.total, 40);
    QVERIFY(e.completo);
    QVERIFY(e.valido);
}

void TestValidacaoDeck::tamanhoAlvo40_sessentaCartas_retornaIncompleto() {
    servico::ServicoDeckbuilder s;
    // Usa o deck de 60 cartas do teste anterior mas com alvo=40
    const auto d_base = deckCom({
        item("p1", "Pikachu", 4), item("p2", "Mew", 4), item("p3", "Iron", 4),
        item("p4", "Rotom", 4),
        item("t1", "Iono", 4, "Trainer"), item("t2", "Boss", 4, "Trainer"),
        item("t3", "Pesq", 4, "Trainer"), item("t4", "Ultra", 4, "Trainer"),
        item("t5", "Nest", 4, "Trainer"), item("t6", "Switch", 4, "Trainer"),
        item("t7", "Tool", 4, "Trainer"),
        item("e1", "Lightning Energy", 16, "Energy", true),
    });
    dominio::Deck d = d_base;
    d.tamanho_alvo = 40;
    const auto e = s.validar(d);
    QCOMPARE(e.total, 60);
    QVERIFY(!e.completo); // 60 != 40
}

void TestValidacaoDeck::mesmoNomeEmSetsDiferentes_violaLimiteDe4() {
    servico::ServicoDeckbuilder s;
    // 4 Lickitung BUS-16 + 4 Lickitung B2-48 + 4 Lickitung DET-16 = 12 cartas
    // do mesmo nome → deve violar (carta_id_api distinto, mas nome igual).
    auto a = item("p1", "Lickitung", 4); a.set_ptcgo = "BUS"; a.numero = "16";
    auto b = item("p2", "Lickitung", 4); b.set_ptcgo = "B2";  b.numero = "48";
    auto c = item("p3", "Lickitung", 4); c.set_ptcgo = "DET"; c.numero = "16";
    const auto e = s.validar(deckCom({ a, b, c }));
    QCOMPARE(e.total, 12);
    QVERIFY(!e.valido);
    // Todos os 3 ids precisam estar marcados pra UI destacar todas as linhas.
    QVERIFY(e.items_acima_limite.contains("p1"));
    QVERIFY(e.items_acima_limite.contains("p2"));
    QVERIFY(e.items_acima_limite.contains("p3"));
}

void TestValidacaoDeck::tentarAdicionarMesmoNomeEmSetDiferente_recusaApos4() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({ item("p1", "Lickitung", 4) }); // já tem 4 BUS-16
    dominio::CartaPokemon c;
    c.id = "p2"; c.nome = "Lickitung"; c.supertipo = "Pokémon";
    c.colecao_ptcgo = "B2"; c.numero = "48";
    QCOMPARE(s.tentarAdicionar(d, c), dominio::ResultadoAdicao::LimiteAtingido);
    QCOMPARE(d.itens.size(), 1); // não criou nova linha
}

void TestValidacaoDeck::mecanicasDoMesmoPokemon_naoCompartilhamLimiteDe4() {
    servico::ServicoDeckbuilder s;
    // REGRA OFICIAL: Pokémon-EX, Pokémon ex, Pokémon V, Pokémon VMAX,
    // Pokémon GX e Mega Pokémon contam como cartas com NOMES DIFERENTES.
    // 4 Dragapult + 4 Dragapult ex + 4 Dragapult VMAX = 12 cartas legais.
    auto a = item("p1", "Dragapult",      4);
    auto b = item("p2", "Dragapult ex",   4);
    auto c = item("p3", "Dragapult VMAX", 4);
    const auto e = s.validar(deckCom({ a, b, c }));
    QCOMPARE(e.total, 12);
    QVERIFY2(e.items_acima_limite.isEmpty(),
             "Mecânicas distintas (ex/VMAX) NÃO compartilham slot de 4");
}

void TestValidacaoDeck::tentarAdicionarPokemonExEm4VMAX_aceita() {
    servico::ServicoDeckbuilder s;
    // Já tenho 4 Dragapult VMAX. Adicionar 1° "Dragapult ex" deve ACEITAR —
    // são nomes literalmente diferentes, slots de 4 separados.
    auto d = deckCom({ item("p1", "Dragapult VMAX", 4) });
    dominio::CartaPokemon c;
    c.id = "p2"; c.nome = "Dragapult ex"; c.supertipo = "Pokémon";
    c.colecao_ptcgo = "TWM"; c.numero = "130";
    QCOMPARE(s.tentarAdicionar(d, c), dominio::ResultadoAdicao::Ok);
    QCOMPARE(d.itens.size(), 2);
}

// ----------------------------------------------------------------------------
// F25.3 — Regra ACE SPEC: só pode haver 1 carta com subtipo "ACE SPEC" no deck,
// somando todas as cartas independente do nome (Trainers diferentes que sejam
// ACE SPEC ainda compartilham o mesmo slot único).
// ----------------------------------------------------------------------------
namespace {
dominio::CartaPokemon cartaAceSpec(const QString& id, const QString& nome) {
    dominio::CartaPokemon c;
    c.id = id; c.nome = nome; c.supertipo = "Trainer";
    c.subtipos = QStringList{"Item", "ACE SPEC"};
    c.colecao_ptcgo = "SVI"; c.numero = "1";
    return c;
}
dominio::DeckItem itemAceSpec(const QString& id, const QString& nome) {
    auto i = item(id, nome, 1, "Trainer", false);
    i.subtipo_ace_spec = true;
    return i;
}
} // anon

void TestValidacaoDeck::tentarAdicionarPrimeiraAceSpec_retornaOk() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d = deckCom({});
    const auto r = s.tentarAdicionar(d, cartaAceSpec("ace1", "Maximum Belt"));
    QCOMPARE(r, dominio::ResultadoAdicao::Ok);
    QCOMPARE(d.itens.size(), 1);
    QVERIFY2(d.itens[0].subtipo_ace_spec,
             "Item criado deve preservar marcador ACE SPEC para validações futuras");
}

void TestValidacaoDeck::tentarAdicionarSegundaAceSpec_retornaLimiteAceSpecAtingido() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d = deckCom({ itemAceSpec("ace1", "Maximum Belt") });
    const auto r = s.tentarAdicionar(d, cartaAceSpec("ace2", "Hero's Cape"));
    QCOMPARE(r, dominio::ResultadoAdicao::LimiteAceSpecAtingido);
    QCOMPARE(d.itens.size(), 1); // 2ª ACE SPEC NÃO entra no deck
}

void TestValidacaoDeck::deckComUmaAceSpec_naoViolaLimite() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({ itemAceSpec("ace1", "Maximum Belt") }));
    QVERIFY(!e.violou_limite_ace_spec);
    QVERIFY(e.items_acima_limite.isEmpty());
}

void TestValidacaoDeck::deckComDuasAceSpec_marcaViolacao() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({
        itemAceSpec("ace1", "Maximum Belt"),
        itemAceSpec("ace2", "Hero's Cape"),
    }));
    QVERIFY(e.violou_limite_ace_spec);
    QVERIFY(!e.valido);
    // Ambos os IDs devem ser destacados na UI
    QVERIFY(e.items_acima_limite.contains("ace1"));
    QVERIFY(e.items_acima_limite.contains("ace2"));
}

void TestValidacaoDeck::trainerNaoAceSpec_naoContaParaLimiteAceSpec() {
    servico::ServicoDeckbuilder s;
    // 4 Iono + 4 Boss + 1 Maximum Belt (única ACE SPEC) → sem violação ACE SPEC
    auto iono  = item("t1", "Iono", 4, "Trainer");
    auto boss  = item("t2", "Boss's Orders", 4, "Trainer");
    const auto e = s.validar(deckCom({ iono, boss, itemAceSpec("ace1", "Maximum Belt") }));
    QVERIFY(!e.violou_limite_ace_spec);
    QVERIFY(!e.items_acima_limite.contains("t1"));
    QVERIFY(!e.items_acima_limite.contains("t2"));
}

void TestValidacaoDeck::tentarAdicionarTrainerSupporter_populaSubtipoTrainer() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d; d.id = "d1"; d.nome = "T";

    dominio::CartaPokemon arven;
    arven.id = "obf-186"; arven.nome = "Arven";
    arven.colecao_ptcgo = "OBF"; arven.numero = "186";
    arven.supertipo = "Trainer";
    arven.subtipos = {"Supporter"};
    arven.regulation_mark = "H";

    const auto r = s.tentarAdicionar(d, arven);
    QCOMPARE(r, dominio::ResultadoAdicao::Ok);
    QCOMPARE(d.itens.size(), 1);
    QCOMPARE(d.itens[0].subtipo_trainer, QStringLiteral("Supporter"));
}

void TestValidacaoDeck::tentarAdicionarComRegulationMark_populaSnapshot() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d; d.id = "d1"; d.nome = "T";

    dominio::CartaPokemon zard;
    zard.id = "obf-125"; zard.nome = "Charizard ex";
    zard.colecao_ptcgo = "OBF"; zard.numero = "125";
    zard.supertipo = "Pokémon";
    zard.subtipos = {"Stage 2"};
    zard.regulation_mark = "H";

    s.tentarAdicionar(d, zard);
    QCOMPARE(d.itens[0].regulation_mark, QStringLiteral("H"));
}

// F38 — removerEmLote: comportamento "apaga linha inteira" (não decrementa)
void TestValidacaoDeck::removerEmLote_removeItensInteirosNaoDecrementaQuantidade() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({
        item("a", "Pikachu",   4),
        item("b", "Charizard", 2),
        item("c", "Bulbasaur", 1),
    });
    s.removerEmLote(d, { "a", "c" });

    QCOMPARE(d.itens.size(), 1);
    QCOMPARE(d.itens[0].carta_id_api, QStringLiteral("b"));
    QCOMPARE(d.itens[0].quantidade,   2);
}

void TestValidacaoDeck::removerEmLote_idsInexistentesIgnoradosSemErro() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({ item("a", "Pikachu", 1) });
    s.removerEmLote(d, { "fantasma-1", "fantasma-2" });
    QCOMPARE(d.itens.size(), 1);
    QCOMPARE(d.itens[0].carta_id_api, QStringLiteral("a"));
}

void TestValidacaoDeck::removerEmLote_listaVazia_naoMudaDeck() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({ item("a", "Pikachu", 3) });
    s.removerEmLote(d, {});
    QCOMPARE(d.itens.size(), 1);
    QCOMPARE(d.itens[0].quantidade, 3);
}

void TestValidacaoDeck::removerEmLote_limpaPivotsCorrespondentes() {
    servico::ServicoDeckbuilder s;
    auto d = deckCom({
        item("a", "Dragapult ex", 4),
        item("b", "Charizard ex", 4),
    });
    d.pivots = QStringList{ "a", "b" };
    s.removerEmLote(d, { "a" });
    QCOMPARE(d.pivots, QStringList{ "b" });
}

QTEST_APPLESS_MAIN(TestValidacaoDeck)
#include "test_validacao_deck.moc"
