// F34.1 — TDD: CriteriosBusca::vazio() em todas as combinações relevantes.

#include "dominio/criterios_busca.h"

#include <QtTest>

class TestCriteriosBusca : public QObject {
    Q_OBJECT
private slots:
    void vazio_porPadrao_retornaTrue();
    void comNome_retornaFalse();
    void comSubtipoPokemon_retornaFalse();
    void comSubtipoTrainer_retornaFalse();
    void comSubtipoEnergia_retornaFalse();
    void comTemHabilidade_retornaFalse();
    void comSupertipo_retornaFalse();
    void comTipoElemental_retornaFalse();
    void comFormatoNaoStandardAtual_retornaFalse();
    void comHpValor_retornaFalse();
    void comSet_retornaFalse();
    void comRaridade_retornaFalse();
    void comMarcaPersonalizada_retornaFalse();
};

void TestCriteriosBusca::vazio_porPadrao_retornaTrue()
{
    dominio::CriteriosBusca c;
    QVERIFY(c.vazio());
}

void TestCriteriosBusca::comNome_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.nome = "Charizard";
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comSubtipoPokemon_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.subtipos_pokemon = {"EX"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comSubtipoTrainer_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.subtipos_trainer = {"Item"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comSubtipoEnergia_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.subtipos_energia = {"Basic"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comTemHabilidade_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.tem_habilidade = dominio::FiltroHabilidade::Tem;
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comSupertipo_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.supertipos = {"Pokémon"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comTipoElemental_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.tipos_elementais = {"Fire"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comFormatoNaoStandardAtual_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::Expandido;
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comHpValor_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.hp_valor = 200;
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comSet_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.sets = {"sv2"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comRaridade_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.raridades = {"Rare Holo"};
    QVERIFY(!c.vazio());
}

void TestCriteriosBusca::comMarcaPersonalizada_retornaFalse()
{
    dominio::CriteriosBusca c;
    c.formato = dominio::FormatoRotacao::Personalizado;
    c.marcas_regulacao = {"H","I","J"};
    QVERIFY(!c.vazio());
}

QTEST_GUILESS_MAIN(TestCriteriosBusca)
#include "test_criterios_busca.moc"
