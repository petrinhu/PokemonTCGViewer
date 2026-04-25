#include "infraestrutura/repositorios/repositorio_cartas_scrydex.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QTest>
#include <QObject>

class TestRepositorioCartasScrydex : public QObject {
    Q_OBJECT
private slots:
    void parsingExtraiRegulationMark();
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

QTEST_APPLESS_MAIN(TestRepositorioCartasScrydex)
#include "test_repositorio_cartas_scrydex.moc"
