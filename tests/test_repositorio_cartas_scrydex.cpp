#include "infraestrutura/repositorios/repositorio_cartas_scrydex.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QTest>
#include <QObject>

class TestRepositorioCartasScrydex : public QObject {
    Q_OBJECT
private slots:
    void parsingExtraiRegulationMark();
    void multiplasCartas();
    void extraiNomeESupertipo();
    void jsonSemDataRetornaVazio();
    void jsonInvalidoNaoCrasha();
};

void TestRepositorioCartasScrydex::parsingExtraiRegulationMark()
{
    const QByteArray json = R"({
        "data": [{
            "id": "scr-001",
            "name": "Test Pokemon",
            "supertype": "Pokémon",
            "regulationMark": "H",
            "set": { "ptcgoCode": "SCR", "name": "Stellar Crown", "id": "scr" },
            "number": "001"
        }]
    })";

    auto cartas = infraestrutura::RepositorioCartasScrydex::parsearJson(json);
    QCOMPARE(cartas.size(), 1);
    QCOMPARE(cartas.first().regulation_mark, QStringLiteral("H"));
}

void TestRepositorioCartasScrydex::multiplasCartas()
{
    const QByteArray json = R"({"data":[
        {"id":"a","name":"Pikachu","supertype":"Pokémon","number":"1","set":{"ptcgoCode":"SVI","id":"svi"}},
        {"id":"b","name":"Raichu","supertype":"Pokémon","number":"2","set":{"ptcgoCode":"SVI","id":"svi"}}
    ]})";
    const auto c = infraestrutura::RepositorioCartasScrydex::parsearJson(json);
    QCOMPARE(c.size(), 2);
    QCOMPARE(c[0].nome, QStringLiteral("Pikachu"));
    QCOMPARE(c[1].nome, QStringLiteral("Raichu"));
}

void TestRepositorioCartasScrydex::extraiNomeESupertipo()
{
    const QByteArray json = R"({"data":[{
        "id":"x","name":"Charizard ex","supertype":"Pokémon","number":"125",
        "set":{"ptcgoCode":"OBF","name":"Obsidian Flames","id":"obf"}
    }]})";
    const auto c = infraestrutura::RepositorioCartasScrydex::parsearJson(json);
    QCOMPARE(c.size(), 1);
    QCOMPARE(c.first().nome,      QStringLiteral("Charizard ex"));
    QCOMPARE(c.first().supertipo, QStringLiteral("Pokémon"));
}

void TestRepositorioCartasScrydex::jsonSemDataRetornaVazio()
{
    QVERIFY(infraestrutura::RepositorioCartasScrydex::parsearJson("{}").isEmpty());
    QVERIFY(infraestrutura::RepositorioCartasScrydex::parsearJson(R"({"data":[]})").isEmpty());
}

void TestRepositorioCartasScrydex::jsonInvalidoNaoCrasha()
{
    // Input malformado/vazio não deve crashar — robustez (relaciona AUD-SEC-7).
    QVERIFY(infraestrutura::RepositorioCartasScrydex::parsearJson("isto nao e json").isEmpty());
    QVERIFY(infraestrutura::RepositorioCartasScrydex::parsearJson(QByteArray()).isEmpty());
}

QTEST_APPLESS_MAIN(TestRepositorioCartasScrydex)
#include "test_repositorio_cartas_scrydex.moc"
