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
    void formatoStandardAtual_usaJanelaInjetada();
    void formatoExpandido_usaListaExpandida();
    void formatoSemLimites_naoEmiteFiltro();
    void formatoPersonalizado_usaMarcasInformadas();
    void sets_geraSetIdOR();
    void raridades_geraRarityComAspas();
    void nomeComHifen_escapaOperador();
    void nomeComDoisPontos_escapaCampo();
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

void TestLuceneBuilder::formatoStandardAtual_usaJanelaInjetada()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::StandardAtual;
    c.marcas_regulacao = {"H","I","J"};
    QCOMPARE(montar(c),
             QString("(regulationMark:H OR regulationMark:I OR regulationMark:J)"));
}

void TestLuceneBuilder::formatoExpandido_usaListaExpandida()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::Expandido;
    c.marcas_regulacao = {"D","E","F","G","H","I","J"};
    QCOMPARE(montar(c),
             QString("(regulationMark:D OR regulationMark:E OR regulationMark:F "
                     "OR regulationMark:G OR regulationMark:H OR regulationMark:I "
                     "OR regulationMark:J)"));
}

void TestLuceneBuilder::formatoSemLimites_naoEmiteFiltro()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::SemLimites;
    c.marcas_regulacao = {"H","I","J"};  // ignorado
    QCOMPARE(montar(c), QString());
}

void TestLuceneBuilder::formatoPersonalizado_usaMarcasInformadas()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::Personalizado;
    c.marcas_regulacao = {"F","G"};
    QCOMPARE(montar(c), QString("(regulationMark:F OR regulationMark:G)"));
}

void TestLuceneBuilder::sets_geraSetIdOR()
{
    dominio::CriteriosBusca c; c.sets = {"sv2", "sv3"};
    QCOMPARE(montar(c), QString("(set.id:sv2 OR set.id:sv3)"));
}

void TestLuceneBuilder::raridades_geraRarityComAspas()
{
    dominio::CriteriosBusca c; c.raridades = {"Rare Holo"};
    QCOMPARE(montar(c), QString("rarity:\"Rare Holo\""));
}

void TestLuceneBuilder::nomeComHifen_escapaOperador()
{
    // "Ho-Oh": o '-' é o operador "prohibit" do Lucene — deve virar literal.
    dominio::CriteriosBusca c; c.nome = "Ho-Oh";
    QCOMPARE(montar(c), QString("name:*Ho\\-Oh*"));
}

void TestLuceneBuilder::nomeComDoisPontos_escapaCampo()
{
    // "Type: Null": o ':' separa campo no Lucene — sem escape, injetaria um
    // campo "Null". Escapado, fica literal; o espaço vira curinga normalmente.
    dominio::CriteriosBusca c; c.nome = "Type: Null";
    QCOMPARE(montar(c), QString("name:*Type\\:*Null*"));
}

QTEST_GUILESS_MAIN(TestLuceneBuilder)
#include "test_lucene_builder.moc"
