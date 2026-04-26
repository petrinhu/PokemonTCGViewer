// F34.2 — TDD: AbaPesquisa::pesquisarComCriterios chama
// IServicoConsultaCartas::consultarCartasComCriterios com os critérios.

#include "apresentacao/widgets/aba_pesquisa.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QTest>
#include <QApplication>
#include <memory>

namespace {

class ServicoFakeAvancada : public dominio::IServicoConsultaCartas {
public:
    void consultarCartas(const QString&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void consultarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}
    void consultarCartasComCriterios(const dominio::CriteriosBusca& c,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override
    {
        m_ultimo = c;
    }

    dominio::CriteriosBusca m_ultimo;
};

class ClienteFake : public dominio::IClienteHttp {
public:
    void get(const QString&, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)>) override {}
    void cancelarPendentes() override {}
};

class CacheFake : public dominio::IGerenciadorCache {
public:
    bool salvarCarta(const dominio::CartaPokemon&) override { return true; }
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString&) const override
        { return std::nullopt; }
    bool salvarImagem(const QString&, const QByteArray&) override { return true; }
    std::optional<QByteArray> recuperarImagem(const QString&) const override
        { return std::nullopt; }
};

} // anon

class TestAbaPesquisaAvancada : public QObject {
    Q_OBJECT
private slots:
    void pesquisarComCriterios_chamaServicoComCriterios();
};

void TestAbaPesquisaAvancada::pesquisarComCriterios_chamaServicoComCriterios()
{
    auto servico = std::make_shared<ServicoFakeAvancada>();
    ClienteFake cliente;
    CacheFake cache;

    apresentacao::AbaPesquisa aba(servico, cliente, cache);

    dominio::CriteriosBusca c;
    c.nome = "Charizard"; c.supertipos = {"Pokémon"};
    aba.pesquisarComCriterios(c);

    QCOMPARE(servico->m_ultimo.nome, QString("Charizard"));
    QCOMPARE(servico->m_ultimo.supertipos, QStringList({"Pokémon"}));
}

QTEST_MAIN(TestAbaPesquisaAvancada)
#include "test_aba_pesquisa_avancada.moc"
