#include "dominio/entidades/regulamentos.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QObject>

class TestRegulamentos : public QObject {
    Q_OBJECT
private slots:
    void standardContemGHI();
    void expandedContemBCDEFGHI();
    void standardNaoContemB();
    void semFiltroRetornaSetVazio();
    void bansStandardInicialmenteVazio();
    void detectarFormato_todasStandard_retornaStandard();
    void detectarFormato_misturaStandardExpanded_retornaExpanded();
    void detectarFormato_temForaExpanded_retornaSemRotacao();
    void detectarFormato_marksVazios_retornaIndeterminado();
};

void TestRegulamentos::standardContemGHI() {
    const auto& marks = dominio::regMarksParaFormato(dominio::FormatoLegal::Standard);
    QVERIFY(marks.contains("G"));
    QVERIFY(marks.contains("H"));
    QVERIFY(marks.contains("I"));
}

void TestRegulamentos::expandedContemBCDEFGHI() {
    const auto& marks = dominio::regMarksParaFormato(dominio::FormatoLegal::Expanded);
    for (const auto& m : { "B","C","D","E","F","G","H","I" })
        QVERIFY(marks.contains(QString(m)));
}

void TestRegulamentos::standardNaoContemB() {
    const auto& marks = dominio::regMarksParaFormato(dominio::FormatoLegal::Standard);
    QVERIFY(!marks.contains("B"));
}

void TestRegulamentos::semFiltroRetornaSetVazio() {
    const auto& marks = dominio::regMarksParaFormato(dominio::FormatoLegal::SemFiltro);
    QVERIFY(marks.isEmpty());
}

void TestRegulamentos::bansStandardInicialmenteVazio() {
    const auto& bans = dominio::bansParaFormato(dominio::FormatoLegal::Standard);
    QVERIFY(bans.isEmpty());
}

void TestRegulamentos::detectarFormato_todasStandard_retornaStandard() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "G"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "H"; b.quantidade = 4; d.itens << b;
    dominio::DeckItem c; c.regulation_mark = "I"; c.quantidade = 52;
    c.supertipo = "Energy"; c.subtipo_basic = true; d.itens << c;
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Standard"));
}

void TestRegulamentos::detectarFormato_misturaStandardExpanded_retornaExpanded() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "G"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "F"; b.quantidade = 4; d.itens << b; // Expanded
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Expanded"));
}

void TestRegulamentos::detectarFormato_temForaExpanded_retornaSemRotacao() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "H"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "A"; b.quantidade = 4; d.itens << b; // fora Expanded
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Sem rotação"));
}

void TestRegulamentos::detectarFormato_marksVazios_retornaIndeterminado() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "H"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = ""; b.quantidade = 4;
    b.supertipo = "Pokémon"; d.itens << b; // não-básica sem mark
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Indeterminado"));
}

QTEST_APPLESS_MAIN(TestRegulamentos)
#include "test_regulamentos.moc"
