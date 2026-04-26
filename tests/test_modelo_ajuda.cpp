#include "apresentacao/widgets/modelo_ajuda.h"

#include <QByteArray>
#include <QtTest>

using apresentacao::ModeloAjuda;
using apresentacao::ModoAjuda;

class TestModeloAjuda : public QObject {
    Q_OBJECT
private slots:
    void parserJsonValido_carregaTodosOsNos();
    void htmlPara_devolveStringDoModoSelecionado();
    void htmlPara_idInexistente_retornaNullopt();
    void placeholder_retornaHtmlPadrao();
    void infantilAusente_retornaFallback();
    void idDuplicado_descartaSegundo();
    void paiInexistente_descartaNo();
    void jsonAusente_marcaErro();
    void jsonMalformado_marcaErro();
};

void TestModeloAjuda::parserJsonValido_carregaTodosOsNos()
{
    const QByteArray json = R"({
        "versao": 1,
        "idioma": "pt-br",
        "nos": [
            {"id": "a", "titulo": "Alfa", "infantil": "<p>iA</p>", "adulto": "<p>aA</p>"},
            {"id": "b", "titulo": "Beta", "pai": "a", "infantil": "<p>iB</p>", "adulto": "<p>aB</p>"},
            {"id": "c", "titulo": "Gama", "infantil": "<p>iC</p>", "adulto": "<p>aC</p>"}
        ]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    QCOMPARE(m.arvore().size(), 3);
    QCOMPARE(m.arvore()[0].id, QStringLiteral("a"));
    QCOMPARE(m.arvore()[1].pai, QStringLiteral("a"));
}

void TestModeloAjuda::htmlPara_devolveStringDoModoSelecionado()
{
    const QByteArray json = R"({
        "versao": 1, "idioma": "pt-br",
        "nos": [{"id": "x", "titulo": "X", "infantil": "<p>iX</p>", "adulto": "<p>aX</p>"}]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    QCOMPARE(m.htmlPara("x", ModoAjuda::Infantil).value(), QStringLiteral("<p>iX</p>"));
    QCOMPARE(m.htmlPara("x", ModoAjuda::Adulto).value(), QStringLiteral("<p>aX</p>"));
}

void TestModeloAjuda::htmlPara_idInexistente_retornaNullopt()
{
    const QByteArray json = R"({"versao": 1, "idioma": "pt-br", "nos": []})";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    QVERIFY(!m.htmlPara("nao_existe", ModoAjuda::Adulto).has_value());
}

void TestModeloAjuda::placeholder_retornaHtmlPadrao()
{
    const QByteArray json = R"({
        "versao": 1, "idioma": "pt-br",
        "nos": [{"id": "vgc.x", "titulo": "X", "placeholder": true}]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    const auto html_inf = m.htmlPara("vgc.x", ModoAjuda::Infantil).value();
    const auto html_adu = m.htmlPara("vgc.x", ModoAjuda::Adulto).value();
    QVERIFY(html_inf.contains(QStringLiteral("desenvolvimento")));
    QVERIFY(html_adu.contains(QStringLiteral("desenvolvimento")));
}

void TestModeloAjuda::infantilAusente_retornaFallback()
{
    const QByteArray json = R"({
        "versao": 1, "idioma": "pt-br",
        "nos": [{"id": "y", "titulo": "Y", "adulto_only": true, "adulto": "<p>aY</p>"}]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    const auto html = m.htmlPara("y", ModoAjuda::Infantil).value();
    QVERIFY(html.contains(QStringLiteral("Modo Adulto")));
}

void TestModeloAjuda::idDuplicado_descartaSegundo()
{
    const QByteArray json = R"({
        "versao": 1, "idioma": "pt-br",
        "nos": [
            {"id": "a", "titulo": "A1", "adulto": "<p>1</p>"},
            {"id": "a", "titulo": "A2", "adulto": "<p>2</p>"}
        ]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    QCOMPARE(m.arvore().size(), 1);
    QCOMPARE(m.htmlPara("a", ModoAjuda::Adulto).value(), QStringLiteral("<p>1</p>"));
}

void TestModeloAjuda::paiInexistente_descartaNo()
{
    const QByteArray json = R"({
        "versao": 1, "idioma": "pt-br",
        "nos": [
            {"id": "a", "titulo": "A", "adulto": "<p>A</p>"},
            {"id": "b", "titulo": "B", "pai": "fantasma", "adulto": "<p>B</p>"}
        ]
    })";
    const auto m = ModeloAjuda::comJsonInline(json);
    QVERIFY(m.carregadoOk());
    QCOMPARE(m.arvore().size(), 1);
    QCOMPARE(m.arvore()[0].id, QStringLiteral("a"));
}

void TestModeloAjuda::jsonAusente_marcaErro()
{
    // F31: master.json é fixo no resource — não há mais variação por
    // idioma na pasta. Este caso vira: bytes inválidos via comJsonInline
    // marcam erro corretamente.
    const auto m = ModeloAjuda::comJsonInline(QByteArray(""));
    QVERIFY(!m.carregadoOk());
    QVERIFY(!m.erro().isEmpty());
}

void TestModeloAjuda::jsonMalformado_marcaErro()
{
    const auto m = ModeloAjuda::comJsonInline(QByteArray("isso nao eh json {{{"));
    QVERIFY(!m.carregadoOk());
    QVERIFY(m.erro().contains(QStringLiteral("JSON inválido")));
}

QTEST_GUILESS_MAIN(TestModeloAjuda)
#include "test_modelo_ajuda.moc"
