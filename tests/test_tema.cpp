#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"
#include "apresentacao/configuracoes/chaves_settings.h"

#include <QTest>
#include <QObject>
#include <QString>
#include <QColor>
#include <QSignalSpy>
#include <QSettings>
#include <QCoreApplication>
#include <QRegularExpression>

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
    void notificador_definirModo_emiteSinalUmaVez();
    void notificador_setarMesmoModo_naoReemite();
    void definirModo_modoEscuro_persisteEmQSettings();
    void aplicar_lendoQSettings_restauraModoSalvo();
    void carregarTemplate_resourceExiste_retornaConteudoNaoVazio();
    void substituirTokens_modoClaro_naoSobraNenhumToken();
    void substituirTokens_modoEscuro_naoSobraNenhumToken();

private:
    void limparSettings();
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

void TestTema::notificador_definirModo_emiteSinalUmaVez() {
    tema::definirModo(tema::ModoTema::Claro);  // estado inicial conhecido
    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).value<tema::ModoTema>(), tema::ModoTema::Escuro);
}

void TestTema::notificador_setarMesmoModo_naoReemite() {
    tema::definirModo(tema::ModoTema::Claro);
    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    tema::definirModo(tema::ModoTema::Claro);  // idempotente
    QCOMPARE(spy.count(), 0);
}

void TestTema::limparSettings() {
    QSettings s;
    s.remove(cfg::APARENCIA_MODO);
    s.sync();
}

void TestTema::definirModo_modoEscuro_persisteEmQSettings() {
    QCoreApplication::setOrganizationName("ptcgviewer");
    QCoreApplication::setApplicationName("PokemonTCGViewer-test");
    limparSettings();

    tema::definirModo(tema::ModoTema::Escuro);

    QSettings s;
    QCOMPARE(s.value(cfg::APARENCIA_MODO).toString(), QStringLiteral("escuro"));
}

void TestTema::aplicar_lendoQSettings_restauraModoSalvo() {
    QCoreApplication::setOrganizationName("ptcgviewer");
    QCoreApplication::setApplicationName("PokemonTCGViewer-test");
    {
        QSettings s;
        s.setValue(cfg::APARENCIA_MODO, QStringLiteral("claro"));
        s.sync();
    }
    tema::aplicar();
    QCOMPARE(tema::modoAtual(), tema::ModoTema::Claro);
    limparSettings();
}

void TestTema::carregarTemplate_resourceExiste_retornaConteudoNaoVazio() {
    const QString tpl = tema::carregarTemplate();
    QVERIFY(!tpl.isEmpty());
    QVERIFY(tpl.contains("@ACENTO@"));   // sanidade do template
    QVERIFY(tpl.contains("@FUNDO@"));
}

void TestTema::substituirTokens_modoClaro_naoSobraNenhumToken() {
    tema::definirModo(tema::ModoTema::Claro);
    const QString resultado = tema::substituirTokens(tema::carregarTemplate());
    static const QRegularExpression token(QStringLiteral("@[A-Z_]+@"));
    QVERIFY2(!token.match(resultado).hasMatch(),
        qPrintable("token não substituído em modoClaro: "
                   + token.match(resultado).captured()));
}

void TestTema::substituirTokens_modoEscuro_naoSobraNenhumToken() {
    tema::definirModo(tema::ModoTema::Escuro);
    const QString resultado = tema::substituirTokens(tema::carregarTemplate());
    static const QRegularExpression token(QStringLiteral("@[A-Z_]+@"));
    QVERIFY2(!token.match(resultado).hasMatch(),
        qPrintable("token não substituído em modoEscuro: "
                   + token.match(resultado).captured()));
}

QTEST_MAIN(TestTema)
#include "test_tema.moc"
