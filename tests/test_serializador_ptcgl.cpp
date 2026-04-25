#include "servico/serializador_ptcgl.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QObject>

namespace {

dominio::DeckItem mk(const QString& id, const QString& nome, const QString& set,
                     const QString& numero, const QString& supertipo, int qtd,
                     bool basica = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = set; i.numero = numero;
    i.supertipo = supertipo; i.subtipo_basic = basica; i.quantidade = qtd;
    return i;
}

dominio::Deck deckCanonico() {
    dominio::Deck d; d.id = "x"; d.nome = "Canonico";
    d.itens = {
        mk("a", "Pikachu ex", "PAL", "191", "Pokémon", 4),
        mk("b", "Mew ex",     "MEW", "161", "Pokémon", 3),
        mk("c", "Budew",      "PRE", "4",   "Pokémon", 2),
        mk("d", "Iono",       "PAL", "91",  "Trainer", 4),
        mk("e", "Boss's Orders","PAL","9",  "Trainer", 4),
        mk("f", "Lightning Energy","SVE","8","Energy", 10, true),
    };
    return d;
}

const QString TEXTO_CANONICO = QStringLiteral(
    "Pokémon: 9\n"
    "4 Pikachu ex PAL 191\n"
    "3 Mew ex MEW 161\n"
    "2 Budew PRE 4\n"
    "\n"
    "Trainer: 8\n"
    "4 Iono PAL 91\n"
    "4 Boss's Orders PAL 9\n"
    "\n"
    "Energy: 10\n"
    "10 Lightning Energy SVE 8\n"
    "\n"
    "Total Cards: 27\n"
);

} // anon

class TestSerializadorPtcgl : public QObject {
    Q_OBJECT
private slots:
    void emitir_deckCompleto_geraFormatoOficialEsperado();
    void parsear_textoOficial_retornaDeckIdentico();
    void parsear_linhaInvalida_retornaErroComLinha();
    void parsear_quantidadeDeBasicaIlimitada_aceita();
};

void TestSerializadorPtcgl::emitir_deckCompleto_geraFormatoOficialEsperado() {
    servico::SerializadorPtcgl s;
    QCOMPARE(s.emitir(deckCanonico()), TEXTO_CANONICO);
}

void TestSerializadorPtcgl::parsear_textoOficial_retornaDeckIdentico() {
    servico::SerializadorPtcgl s;
    const auto r = s.parsear(TEXTO_CANONICO);
    auto* deck = std::get_if<dominio::Deck>(&r);
    QVERIFY2(deck, "parser deveria ter retornado um Deck");
    QCOMPARE(deck->itens.size(), 6);
    QCOMPARE(s.emitir(*deck), TEXTO_CANONICO);
}

void TestSerializadorPtcgl::parsear_linhaInvalida_retornaErroComLinha() {
    servico::SerializadorPtcgl s;
    const QString texto = QStringLiteral(
        "Pokémon: 4\n4 Pikachu ex PAL 191\nlinha invalida sem padrão\n");
    const auto r = s.parsear(texto);
    auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r);
    QVERIFY2(erro, "parser deveria ter retornado erro");
    QCOMPARE(erro->linha, 3);
}

void TestSerializadorPtcgl::parsear_quantidadeDeBasicaIlimitada_aceita() {
    servico::SerializadorPtcgl s;
    const QString texto = QStringLiteral(
        "Energy: 15\n15 Lightning Energy SVE 8\n\nTotal Cards: 15\n");
    const auto r = s.parsear(texto);
    auto* deck = std::get_if<dominio::Deck>(&r);
    QVERIFY(deck);
    QCOMPARE(deck->itens.size(), 1);
    QCOMPARE(deck->itens[0].quantidade, 15);
}

QTEST_APPLESS_MAIN(TestSerializadorPtcgl)
#include "test_serializador_ptcgl.moc"
