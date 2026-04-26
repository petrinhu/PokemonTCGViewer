#include "apresentacao/widgets/modelo_ajuda.h"

#include <QByteArray>
#include <QtTest>

using apresentacao::ModeloAjuda;
using apresentacao::ModoAjuda;

class TestModeloAjuda : public QObject {
    Q_OBJECT
private slots:
    void parserJsonValido_carregaTodosOsNos();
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

QTEST_GUILESS_MAIN(TestModeloAjuda)
#include "test_modelo_ajuda.moc"
