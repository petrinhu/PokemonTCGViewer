#include "dominio/entidades/regulamentos.h"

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

QTEST_APPLESS_MAIN(TestRegulamentos)
#include "test_regulamentos.moc"
