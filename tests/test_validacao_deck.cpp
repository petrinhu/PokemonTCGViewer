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

QTEST_APPLESS_MAIN(TestValidacaoDeck)
#include "test_validacao_deck.moc"
