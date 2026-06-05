// AUD-QA-2: cobertura do parse de standings do Limitless (era 0%).
// parsearResultado é exposto como estático — parse puro JSON->entidade, sem rede.

#include "infraestrutura/repositorios/repositorio_resultados_limitless.h"
#include "dominio/interfaces/i_repositorio_resultados.h"

#include <QtTest>
#include <QJsonDocument>
#include <QJsonObject>

using infraestrutura::RepositorioResultadosLimitless;

static QJsonObject obj(const char* json)
{
    return QJsonDocument::fromJson(QByteArray(json)).object();
}

class TestRepositorioResultadosLimitless : public QObject {
    Q_OBJECT
private slots:
    void parsearResultadoMapeiaCampos();
    void dropNuloViraMenosUm();
    void dropPresenteEhUsado();
};

void TestRepositorioResultadosLimitless::parsearResultadoMapeiaCampos()
{
    const QJsonObject torneio = obj(R"({"id":"t1","name":"Regional SP","date":"2026-05-01"})");
    const QJsonObject standing = obj(R"({
        "player":"abc","name":"Ash Ketchum","country":"BR","placing":3,
        "record":{"wins":7,"losses":2,"ties":1},
        "drop":null,
        "deck":{"id":"d1","name":"Charizard ex","icons":["fire","colorless"]}
    })");

    const auto r = RepositorioResultadosLimitless::parsearResultado(standing, torneio);
    QCOMPARE(r.id_torneio,        QStringLiteral("t1"));
    QCOMPARE(r.nome_torneio,      QStringLiteral("Regional SP"));
    QCOMPARE(r.nome_jogador,      QStringLiteral("Ash Ketchum"));
    QCOMPARE(r.pais,              QStringLiteral("BR"));
    QCOMPARE(r.colocacao,         3);
    QCOMPARE(r.vitorias,          7);
    QCOMPARE(r.derrotas,          2);
    QCOMPARE(r.empates,           1);
    QCOMPARE(r.deck_nome,         QStringLiteral("Charizard ex"));
    QCOMPARE(r.deck_icones.size(), 2);
}

void TestRepositorioResultadosLimitless::dropNuloViraMenosUm()
{
    const QJsonObject torneio  = obj(R"({"id":"t","name":"X","date":"2026-01-01"})");
    const QJsonObject standing = obj(R"({"placing":1,"drop":null,"record":{},"deck":{"name":"Y"}})");
    const auto r = RepositorioResultadosLimitless::parsearResultado(standing, torneio);
    QCOMPARE(r.round_desistencia, -1);
    QCOMPARE(r.deck_nome, QStringLiteral("Y"));
}

void TestRepositorioResultadosLimitless::dropPresenteEhUsado()
{
    const QJsonObject torneio  = obj(R"({"id":"t","name":"X","date":"2026-01-01"})");
    const QJsonObject standing = obj(R"({"placing":1,"drop":5,"record":{},"deck":{"name":"Y"}})");
    const auto r = RepositorioResultadosLimitless::parsearResultado(standing, torneio);
    QCOMPARE(r.round_desistencia, 5);
}

QTEST_APPLESS_MAIN(TestRepositorioResultadosLimitless)
#include "test_repositorio_resultados_limitless.moc"
