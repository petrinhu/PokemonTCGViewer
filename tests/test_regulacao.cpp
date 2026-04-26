#include "dominio/regulacao.h"

#include <QtTest>

using dominio::regulacao::calcularJanela;

class TestRegulacao : public QObject {
    Q_OBJECT
private slots:
    void janelaPadrao_J2();
    void janelaSemAnteriores();
    void janelaComMuitosAnteriores_truncaEmA();
    void anteriores_negativo_retornaVazio();
    void atualMinuscula_normalizaParaMaiuscula();
    void atualNaoLetra_retornaVazio();
    void atualForaAZ_retornaVazio();
    void overloadString_funciona();
    void overloadStringVazia_retornaVazio();
};

void TestRegulacao::janelaPadrao_J2()
{
    QCOMPARE(calcularJanela(QChar('J'), 2),
             (QStringList{QStringLiteral("H"), QStringLiteral("I"), QStringLiteral("J")}));
}

void TestRegulacao::janelaSemAnteriores()
{
    QCOMPARE(calcularJanela(QChar('J'), 0), (QStringList{QStringLiteral("J")}));
}

void TestRegulacao::janelaComMuitosAnteriores_truncaEmA()
{
    // C com 5 anteriores → A,B,C (não vai para letras antes de A).
    QCOMPARE(calcularJanela(QChar('C'), 5),
             (QStringList{QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C")}));
}

void TestRegulacao::anteriores_negativo_retornaVazio()
{
    QCOMPARE(calcularJanela(QChar('J'), -1), QStringList{});
}

void TestRegulacao::atualMinuscula_normalizaParaMaiuscula()
{
    QCOMPARE(calcularJanela(QChar('j'), 1),
             (QStringList{QStringLiteral("I"), QStringLiteral("J")}));
}

void TestRegulacao::atualNaoLetra_retornaVazio()
{
    QCOMPARE(calcularJanela(QChar('1'), 2), QStringList{});
    QCOMPARE(calcularJanela(QChar('@'), 2), QStringList{});
}

void TestRegulacao::atualForaAZ_retornaVazio()
{
    // Caracteres não-ASCII com isLetter true (ex.: 'Ç') são rejeitados
    // porque não cabem no range A-Z.
    QCOMPARE(calcularJanela(QChar(0x00C7), 2), QStringList{});  // Ç
}

void TestRegulacao::overloadString_funciona()
{
    QCOMPARE(calcularJanela(QStringLiteral("J"), 2),
             (QStringList{QStringLiteral("H"), QStringLiteral("I"), QStringLiteral("J")}));
}

void TestRegulacao::overloadStringVazia_retornaVazio()
{
    QCOMPARE(calcularJanela(QString(), 2), QStringList{});
}

QTEST_GUILESS_MAIN(TestRegulacao)
#include "test_regulacao.moc"
