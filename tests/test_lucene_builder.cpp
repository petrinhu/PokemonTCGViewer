// F34.2 — TDD: lucene_builder::montar produz query Lucene server-side.

#include "dominio/lucene_builder.h"
#include "dominio/criterios_busca.h"

#include <QtTest>

using dominio::lucene_builder::montar;

class TestLuceneBuilder : public QObject {
    Q_OBJECT
private slots:
    void vazio_retornaStringVazia();
    void apenasNome_geraQueryNome();
    void apenasNomeMultipalavra_geraWildcards();
    void supertipoPokemon_geraSupertypeField();
    void tiposElementais_geraTypesAndOr();
    void combinacaoNomeSupertipoTipos_separadoPorAnd();
};

void TestLuceneBuilder::vazio_retornaStringVazia()
{
    QCOMPARE(montar({}), QString());
}

void TestLuceneBuilder::apenasNome_geraQueryNome()
{
    dominio::CriteriosBusca c; c.nome = "Charizard";
    QCOMPARE(montar(c), QString("name:*Charizard*"));
}

void TestLuceneBuilder::apenasNomeMultipalavra_geraWildcards()
{
    dominio::CriteriosBusca c; c.nome = "Mr Mime";
    QCOMPARE(montar(c), QString("name:*Mr*Mime*"));
}

void TestLuceneBuilder::supertipoPokemon_geraSupertypeField()
{
    dominio::CriteriosBusca c; c.supertipos = {"Pokémon"};
    QCOMPARE(montar(c), QString("supertype:Pokémon"));
}

void TestLuceneBuilder::tiposElementais_geraTypesAndOr()
{
    dominio::CriteriosBusca c; c.tipos_elementais = {"Fire", "Water"};
    QCOMPARE(montar(c), QString("(types:Fire OR types:Water)"));
}

void TestLuceneBuilder::combinacaoNomeSupertipoTipos_separadoPorAnd()
{
    dominio::CriteriosBusca c;
    c.nome = "Charizard";
    c.supertipos = {"Pokémon"};
    c.tipos_elementais = {"Fire"};
    QCOMPARE(montar(c),
             QString("name:*Charizard* AND supertype:Pokémon AND types:Fire"));
}

QTEST_GUILESS_MAIN(TestLuceneBuilder)
#include "test_lucene_builder.moc"
