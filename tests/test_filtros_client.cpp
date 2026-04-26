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

dominio::CartaPokemon cartaTrainer(const QString& nome,
                                   const QStringList& subtipos)
{
    dominio::CartaPokemon c;
    c.nome = nome;
    c.supertipo = "Trainer";
    c.subtipos = subtipos;
    return c;
}

dominio::CartaPokemon cartaEnergia(const QString& nome,
                                   const QStringList& subtipos)
{
    dominio::CartaPokemon c;
    c.nome = nome;
    c.supertipo = "Energy";
    c.subtipos = subtipos;
    return c;
}

dominio::CartaPokemon cartaComHp(const QString& nome, const QString& hp)
{
    dominio::CartaPokemon c;
    c.nome = nome;
    c.supertipo = "Pokémon";
    c.hp = hp;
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
    void subtipoTrainer_Item_filtra();
    void subtipoTrainer_AceSpec_filtra();
    void subtipoTrainer_naoCasaPokemon();
    void subtipoEnergia_Basic_filtra();
    void subtipoEnergia_Special_filtra();
    void temHabilidade_Tem_filtraSoComHabilidade();
    void temHabilidade_NaoTem_filtraSoSemHabilidade();
    void hpValorZero_naoFiltra();
    void hpMaiorOuIgual_filtraCorreto();
    void hpMenorOuIgual_filtraCorreto();
    void hpExatamenteIgual_filtraCorreto();
    void hp_naoCasaCartaSemHp();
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

void TestFiltrosClient::subtipoTrainer_Item_filtra()
{
    QVector<dominio::CartaPokemon> cs{
        cartaTrainer("Ultra Ball", {"Item"}),
        cartaTrainer("Iono",       {"Supporter"}),
    };
    dominio::CriteriosBusca c;
    c.subtipos_trainer = {"Item"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::subtipoTrainer_AceSpec_filtra()
{
    QVector<dominio::CartaPokemon> cs{
        cartaTrainer("Maximum Belt", {"Tool", "ACE SPEC"}),
        cartaTrainer("Ultra Ball",   {"Item"}),
    };
    dominio::CriteriosBusca c;
    c.subtipos_trainer = {"ACE SPEC"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::subtipoTrainer_naoCasaPokemon()
{
    // Quando chip Trainer ativo, Pokémon NÃO passa.
    QVector<dominio::CartaPokemon> cs{
        cartaPokemon("Pikachu"),
        cartaTrainer("Ultra Ball", {"Item"}),
    };
    dominio::CriteriosBusca c;
    c.subtipos_trainer = {"Item"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::subtipoEnergia_Basic_filtra()
{
    QVector<dominio::CartaPokemon> cs{
        cartaEnergia("Basic Fire Energy",     {"Basic"}),
        cartaEnergia("Double Turbo Energy",   {"Special"}),
    };
    dominio::CriteriosBusca c;
    c.subtipos_energia = {"Basic"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::subtipoEnergia_Special_filtra()
{
    QVector<dominio::CartaPokemon> cs{
        cartaEnergia("Basic Fire Energy",   {"Basic"}),
        cartaEnergia("Double Turbo Energy", {"Special"}),
    };
    dominio::CriteriosBusca c;
    c.subtipos_energia = {"Special"};
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::temHabilidade_Tem_filtraSoComHabilidade()
{
    auto comHab = cartaPokemon("Gardevoir ex");
    comHab.habilidades.append({"Ability", "Psychic Embrace", "..."});

    QVector<dominio::CartaPokemon> cs{ comHab, cartaPokemon("Pikachu") };
    dominio::CriteriosBusca c;
    c.tem_habilidade = dominio::FiltroHabilidade::Tem;
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::temHabilidade_NaoTem_filtraSoSemHabilidade()
{
    auto comHab = cartaPokemon("Gardevoir ex");
    comHab.habilidades.append({"Ability", "Psychic Embrace", "..."});

    QVector<dominio::CartaPokemon> cs{ comHab, cartaPokemon("Pikachu") };
    dominio::CriteriosBusca c;
    c.tem_habilidade = dominio::FiltroHabilidade::NaoTem;
    auto res = dominio::filtros_client::aplicar(cs, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().nome, QString("Pikachu"));
}

void TestFiltrosClient::hpValorZero_naoFiltra()
{
    QVector<dominio::CartaPokemon> cs{ cartaComHp("Pikachu", "60") };
    dominio::CriteriosBusca c;  // hp_valor = 0 (default)
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::hpMaiorOuIgual_filtraCorreto()
{
    QVector<dominio::CartaPokemon> cs{
        cartaComHp("Pikachu", "60"),
        cartaComHp("Charizard ex", "330"),
    };
    dominio::CriteriosBusca c;
    c.hp_operador = dominio::OperadorHp::MaiorOuIgual; c.hp_valor = 200;
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::hpMenorOuIgual_filtraCorreto()
{
    QVector<dominio::CartaPokemon> cs{
        cartaComHp("Pikachu", "60"),
        cartaComHp("Charizard ex", "330"),
    };
    dominio::CriteriosBusca c;
    c.hp_operador = dominio::OperadorHp::MenorOuIgual; c.hp_valor = 100;
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::hpExatamenteIgual_filtraCorreto()
{
    QVector<dominio::CartaPokemon> cs{
        cartaComHp("Pikachu", "60"),
        cartaComHp("Pikachu V", "200"),
    };
    dominio::CriteriosBusca c;
    c.hp_operador = dominio::OperadorHp::ExatamenteIgual; c.hp_valor = 200;
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 1);
}

void TestFiltrosClient::hp_naoCasaCartaSemHp()
{
    // Trainer não tem HP — quando filtro HP ativo, são excluídos.
    QVector<dominio::CartaPokemon> cs{ cartaTrainer("Ultra Ball", {"Item"}) };
    dominio::CriteriosBusca c;
    c.hp_operador = dominio::OperadorHp::MaiorOuIgual; c.hp_valor = 1;
    QCOMPARE(dominio::filtros_client::aplicar(cs, c).size(), 0);
}

QTEST_GUILESS_MAIN(TestFiltrosClient)
#include "test_filtros_client.moc"
