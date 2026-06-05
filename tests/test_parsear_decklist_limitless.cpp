// AUD-QA-2: cobertura do parser HTML de decklist do Limitless (era 7%).
// Parser puro (função livre), testável sem rede. Cobre extração de título,
// seções/supertipo, cartas, o fallback de nome e o clamp de quantidade (SEC-7).

#include "infraestrutura/repositorios/parsear_decklist_limitless.h"
#include "dominio/entidades/deck.h"

#include <QtTest>

using infraestrutura::parsearDecklistLimitless;

class TestParsearDecklistLimitless : public QObject {
    Q_OBJECT
private slots:
    void extraiTituloSecoesECartas();
    void clampQuantidadeForaDeRange();
    void htmlVazioUsaFallbackESemItens();
};

static QByteArray fixtureHtml()
{
    return QByteArrayLiteral(
        "<html><head><title>Charizard ex - Limitless</title></head><body>"
        "<h2>Pokémon (3)</h2>"
        "<div class=\"decklist-card\" data-set=\"OBF\" data-number=\"125\">"
          "<a href=\"#\"><span class=\"card-count\">3</span>"
          "<span class=\"card-name\">Charizard ex</span></a></div>"
        "<h2>Trainer (2)</h2>"
        "<div class=\"decklist-card\" data-set=\"SVI\" data-number=\"196\">"
          "<a href=\"#\"><span class=\"card-count\">2</span>"
          "<span class=\"card-name\">Professor's Research</span></a></div>"
        "<h2>Energy (1)</h2>"
        "<div class=\"decklist-card\" data-set=\"SVE\" data-number=\"1\">"
          "<a href=\"#\"><span class=\"card-count\">1</span>"
          "<span class=\"card-name\">Basic Fire Energy</span></a></div>"
        "</body></html>");
}

void TestParsearDecklistLimitless::extraiTituloSecoesECartas()
{
    const dominio::Deck d = parsearDecklistLimitless(fixtureHtml());
    QCOMPARE(d.nome, QStringLiteral("Charizard ex"));
    QCOMPARE(d.itens.size(), 3);

    QCOMPARE(d.itens[0].nome,       QStringLiteral("Charizard ex"));
    QCOMPARE(d.itens[0].quantidade, 3);
    QCOMPARE(d.itens[0].set_ptcgo,  QStringLiteral("OBF"));
    QCOMPARE(d.itens[0].numero,     QStringLiteral("125"));
    QCOMPARE(d.itens[0].supertipo,  QStringLiteral("Pokémon"));

    QCOMPARE(d.itens[1].supertipo,  QStringLiteral("Trainer"));
    QCOMPARE(d.itens[2].supertipo,  QStringLiteral("Energy"));
}

void TestParsearDecklistLimitless::clampQuantidadeForaDeRange()
{
    // card-count 99 -> qBound(1,99,60)=60 ; card-count 0 -> 1 (AUD-SEC-7).
    const QByteArray html = QByteArrayLiteral(
        "<title>X - Limitless</title><h2>Pokémon (2)</h2>"
        "<div class=\"decklist-card\" data-set=\"OBF\" data-number=\"125\">"
          "<a href=\"#\"><span class=\"card-count\">99</span>"
          "<span class=\"card-name\">Charizard ex</span></a></div>"
        "<div class=\"decklist-card\" data-set=\"OBF\" data-number=\"126\">"
          "<a href=\"#\"><span class=\"card-count\">0</span>"
          "<span class=\"card-name\">Pidgey</span></a></div>");
    const dominio::Deck d = parsearDecklistLimitless(html);
    QCOMPARE(d.itens.size(), 2);
    QCOMPARE(d.itens[0].quantidade, 60);
    QCOMPARE(d.itens[1].quantidade, 1);
}

void TestParsearDecklistLimitless::htmlVazioUsaFallbackESemItens()
{
    const dominio::Deck d = parsearDecklistLimitless(QByteArray());
    QVERIFY(d.itens.isEmpty());
    QCOMPARE(d.nome, QStringLiteral("Importado do Limitless"));  // fallback
}

QTEST_APPLESS_MAIN(TestParsearDecklistLimitless)
#include "test_parsear_decklist_limitless.moc"
