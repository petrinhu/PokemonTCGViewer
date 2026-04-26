// F29 — teste de aceitação do botão Stop na aba de pesquisa.
//
// Cobre:
//   - Estado inicial: Buscar habilitado, Stop desabilitado.
//   - Após disparar busca: Buscar/Reload desabilitados, Stop habilitado.
//   - Clicar Stop: chama IClienteHttp::cancelarPendentes() e restaura UI.

#include "apresentacao/widgets/aba_pesquisa.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QTest>
#include <QPushButton>
#include <QApplication>
#include <memory>

namespace {

// Serviço fake: guarda o callback sem chamá-lo, simulando "request em vôo".
class ServicoFake : public dominio::IServicoConsultaCartas {
public:
    using CallbackBusca = std::function<void(QVector<dominio::CartaPokemon>, QString)>;
    using CallbackId    = std::function<void(dominio::CartaPokemon, QString)>;

    void consultarCartas(const QString&, CallbackBusca cb) override
    {
        m_callback_pendente = std::move(cb);
    }
    void consultarCartaPorId(const QString&, CallbackId) override {}
    void consultarCartasComCriterios(const dominio::CriteriosBusca&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}

    CallbackBusca m_callback_pendente;
};

class ClienteFake : public dominio::IClienteHttp {
public:
    void get(const QString&, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)>) override {}

    void cancelarPendentes() override { ++m_cancelamentos; }

    int m_cancelamentos{0};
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

QPushButton* botaoComTexto(QWidget* raiz, const QString& texto)
{
    for (QPushButton* b : raiz->findChildren<QPushButton*>())
        if (b->text() == texto) return b;
    return nullptr;
}

} // anon

class TestAbaPesquisaStop : public QObject {
    Q_OBJECT
private slots:
    // F29 RED — botão Stop deve existir, começar desabilitado.
    void estadoInicial_StopDesabilitado();

    // F29 RED — após disparar pesquisar, Stop habilita e Buscar desabilita.
    void aposDispararBusca_StopHabilitado();

    // F29 RED — clicar Stop chama cancelarPendentes e restaura estado.
    void aoClicarStop_CancelaERestaura();
};

void TestAbaPesquisaStop::estadoInicial_StopDesabilitado()
{
    auto servico = std::make_shared<ServicoFake>();
    ClienteFake cliente;
    CacheFake cache;
    apresentacao::AbaPesquisa aba(servico, cliente, cache);

    auto* buscar = botaoComTexto(&aba, "Buscar");
    auto* stop   = botaoComTexto(&aba, "Stop");

    QVERIFY2(buscar, "botão Buscar não encontrado");
    QVERIFY2(stop,   "botão Stop não encontrado");
    QVERIFY(buscar->isEnabled());
    QVERIFY(!stop->isEnabled());
}

void TestAbaPesquisaStop::aposDispararBusca_StopHabilitado()
{
    auto servico = std::make_shared<ServicoFake>();
    ClienteFake cliente;
    CacheFake cache;
    apresentacao::AbaPesquisa aba(servico, cliente, cache);

    aba.pesquisarExterno("pikachu"); // ≥ 3 chars

    auto* buscar = botaoComTexto(&aba, "Buscar");
    auto* stop   = botaoComTexto(&aba, "Stop");
    QVERIFY(!buscar->isEnabled());
    QVERIFY(stop->isEnabled());
}

void TestAbaPesquisaStop::aoClicarStop_CancelaERestaura()
{
    auto servico = std::make_shared<ServicoFake>();
    ClienteFake cliente;
    CacheFake cache;
    apresentacao::AbaPesquisa aba(servico, cliente, cache);

    aba.pesquisarExterno("pikachu");
    QCOMPARE(cliente.m_cancelamentos, 0);

    auto* stop = botaoComTexto(&aba, "Stop");
    QVERIFY(stop->isEnabled());
    stop->click();

    QCOMPARE(cliente.m_cancelamentos, 1);

    auto* buscar = botaoComTexto(&aba, "Buscar");
    QVERIFY(buscar->isEnabled());
    QVERIFY(!stop->isEnabled());
}

QTEST_MAIN(TestAbaPesquisaStop)
#include "test_aba_pesquisa_stop.moc"
