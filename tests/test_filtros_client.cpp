// F34.1 — TDD: filtros_client::aplicar com predicados client-side de subtipos.

#include "dominio/filtros_client.h"
#include "dominio/criterios_busca.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QtTest>

namespace {

dominio::CartaPokemon cartaPokemon(const QString& nome,
                                   const QStringList& subtipos = {})
{
    dominio::CartaPokemon c;
    c.nome = nome;
    c.supertipo = "Pokémon";
    c.subtipos = subtipos;
    return c;
}

} // anon

class TestFiltrosClient : public QObject {
    Q_OBJECT
private slots:
    void vazio_naoFiltra();
    void subtipoEx_filtraPorNomeOuSubtipo();
    void subtipoMega_filtraPorPrefixoOuSubtipo();
    void subtipoV_filtraVeVMAXeVSTAR();
    void subtipoSinglePrize_excluiMultiPrize();
};

void TestFiltrosClient::vazio_naoFiltra()
{
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("Charizard ex"),
        cartaPokemon("Pikachu"),
    };
    dominio::CriteriosBusca c;
    auto res = dominio::filtros_client::aplicar(cs, c);
    QCOMPARE(res.size(), cs.size());
    QCOMPARE(res.first().nome, cs.first().nome);
    QCOMPARE(res.last().nome,  cs.last().nome);
}

void TestFiltrosClient::subtipoEx_filtraPorNomeOuSubtipo()
{
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("Charizard ex"),
        cartaPokemon("Charizard-EX", {"EX"}),
        cartaPokemon("Pikachu"),
    };
    dominio::CriteriosBusca c;
    c.subtipos_pokemon = {"EX"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 2);
}

void TestFiltrosClient::subtipoMega_filtraPorPrefixoOuSubtipo()
{
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("M Charizard EX", {"Mega"}),
        cartaPokemon("Charizard ex"),
    };
    dominio::CriteriosBusca c;
    c.subtipos_pokemon = {"Mega"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::subtipoV_filtraVeVMAXeVSTAR()
{
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("Eevee V"),
        cartaPokemon("Eevee VMAX"),
        cartaPokemon("Eevee VSTAR"),
        cartaPokemon("Pikachu"),
    };
    dominio::CriteriosBusca c;
    c.subtipos_pokemon = {"V"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 3);
}

void TestFiltrosClient::subtipoSinglePrize_excluiMultiPrize()
{
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("Pikachu"),
        cartaPokemon("Charizard ex"),
        cartaPokemon("Eevee V"),
    };
    dominio::CriteriosBusca c;
    c.subtipos_pokemon = {"SinglePrize"};
    auto res = dominio::filtros_client::aplicar(cs, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().nome, QString("Pikachu"));
}

QTEST_GUILESS_MAIN(TestFiltrosClient)
#include "test_filtros_client.moc"
