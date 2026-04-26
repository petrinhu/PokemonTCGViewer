// F34.2 — TDD: ServicoConsultaCartas::consultarCartasComCriterios
// compõe Lucene via lucene_builder e aplica filtros_client residuais.

#include "servico/servico_consulta_cartas.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/criterios_busca.h"

#include <QtTest>
#include <memory>

namespace {

class RepositorioFake : public dominio::IRepositorioCartas {
public:
    void buscarCartas(const QString& consulta, int /*pagina*/, int /*tam*/,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> cb) override
    {
        m_ultima_consulta = consulta;
        cb(m_resposta, {});
    }
    void buscarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}

    bool disponivel() const override { return true; }

    QString                         m_ultima_consulta;
    QVector<dominio::CartaPokemon>  m_resposta;
};

dominio::CartaPokemon ptr(const QString& nome,
                          const QString& supertipo,
                          const QString& hp = "")
{
    dominio::CartaPokemon c; c.nome = nome; c.supertipo = supertipo; c.hp = hp; return c;
}

} // anon

class TestServicoConsultaCriterios : public QObject {
    Q_OBJECT
private slots:
    void chamaRepoComLuceneEsperado();
    void aplicaFiltrosClient();
    void criteriosVazios_retornaErroSemBaterRepo();
};

void TestServicoConsultaCriterios::chamaRepoComLuceneEsperado()
{
    auto repo = std::make_shared<RepositorioFake>();
    servico::ServicoConsultaCartas svc(repo);

    dominio::CriteriosBusca c;
    c.nome = "Charizard"; c.supertipos = {"Pokémon"};

    svc.consultarCartasComCriterios(c, [](auto, auto){});

    QCOMPARE(repo->m_ultima_consulta,
             QString("name:*Charizard* AND supertype:Pokémon"));
}

void TestServicoConsultaCriterios::aplicaFiltrosClient()
{
    auto repo = std::make_shared<RepositorioFake>();
    repo->m_resposta = {
        ptr("Pikachu",     "Pokémon", "60"),
        ptr("Charizard ex","Pokémon", "330"),
    };
    servico::ServicoConsultaCartas svc(repo);

    dominio::CriteriosBusca c;
    c.supertipos = {"Pokémon"};
    c.hp_operador = dominio::OperadorHp::MaiorOuIgual; c.hp_valor = 200;

    QVector<dominio::CartaPokemon> recebidas;
    svc.consultarCartasComCriterios(c,
        [&](QVector<dominio::CartaPokemon> r, QString){ recebidas = r; });

    QCOMPARE(recebidas.size(), 1);
    QCOMPARE(recebidas.first().nome, QString("Charizard ex"));
}

void TestServicoConsultaCriterios::criteriosVazios_retornaErroSemBaterRepo()
{
    auto repo = std::make_shared<RepositorioFake>();
    servico::ServicoConsultaCartas svc(repo);

    dominio::CriteriosBusca c;  // vazio
    QString erroRecebido;
    svc.consultarCartasComCriterios(c,
        [&](QVector<dominio::CartaPokemon>, QString e){ erroRecebido = e; });

    QVERIFY(!erroRecebido.isEmpty());
    QCOMPARE(repo->m_ultima_consulta, QString());
}

QTEST_GUILESS_MAIN(TestServicoConsultaCriterios)
#include "test_servico_consulta_criterios.moc"
