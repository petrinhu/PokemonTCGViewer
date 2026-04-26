#include "apresentacao/tema/tema.h"

#include <QTest>
#include <QObject>
#include <QString>
#include <QColor>

class TestTema : public QObject {
    Q_OBJECT
private slots:
    void hover_modoClaro_ehHexValido();
    void hover_modoEscuro_ehHexValido();
    void alternada_modoClaro_ehHexValido();
    void alternada_modoEscuro_ehHexValido();
    void focusHalo_modoClaro_ehHexValido();
    void focusHalo_modoEscuro_ehHexValido();
    void cor_acentoCor_igualAcentoStr();
    void cor_hoverCor_igualHoverStr();
    void cor_superficieCor_igualSuperficieStr();
};

namespace {
[[maybe_unused]] bool ehHexValido(const QString& s) {
    return s.startsWith('#') && (s.size() == 7 || s.size() == 9);
}
} // anon

void TestTema::hover_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::hover()),
        qPrintable("hover claro=" + tema::hover()));
}
void TestTema::hover_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::hover()),
        qPrintable("hover escuro=" + tema::hover()));
}
void TestTema::alternada_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::alternada()),
        qPrintable("alternada claro=" + tema::alternada()));
}
void TestTema::alternada_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::alternada()),
        qPrintable("alternada escuro=" + tema::alternada()));
}
void TestTema::focusHalo_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::focusHalo()),
        qPrintable("focusHalo claro=" + tema::focusHalo()));
}
void TestTema::focusHalo_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::focusHalo()),
        qPrintable("focusHalo escuro=" + tema::focusHalo()));
}

void TestTema::cor_acentoCor_igualAcentoStr() {
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(tema::acentoCor(), QColor(tema::acento()));
}
void TestTema::cor_hoverCor_igualHoverStr() {
    tema::definirModo(tema::ModoTema::Claro);
    QCOMPARE(tema::hoverCor(), QColor(tema::hover()));
}
void TestTema::cor_superficieCor_igualSuperficieStr() {
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(tema::superficieCor(), QColor(tema::superficie()));
}

QTEST_MAIN(TestTema)
#include "test_tema.moc"
