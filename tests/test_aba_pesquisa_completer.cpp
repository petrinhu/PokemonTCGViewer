// F34.1 — autocomplete via QCompleter populado do cache local.

#include "apresentacao/widgets/aba_pesquisa.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QTest>
#include <QApplication>
#include <QCompleter>
#include <QStringListModel>
#include <QLineEdit>
#include <memory>

namespace {

class ServicoFake : public dominio::IServicoConsultaCartas {
public:
    void consultarCartas(const QString&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void consultarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}
    void consultarCartasComCriterios(const dominio::CriteriosBusca&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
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
    QStringList listarNomesConhecidos() const override
        { return {"Charizard", "Pikachu", "Pichu"}; }
};

} // anon

class TestAbaPesquisaCompleter : public QObject {
    Q_OBJECT
private slots:
    void completerPopulaDoCache();
};

void TestAbaPesquisaCompleter::completerPopulaDoCache()
{
    auto servico = std::make_shared<ServicoFake>();
    ClienteFake cliente;
    CacheFake cache;

    apresentacao::AbaPesquisa aba(servico, cliente, cache);

    auto* campo = aba.findChild<QLineEdit*>();
    QVERIFY(campo);
    QCompleter* comp = campo->completer();
    QVERIFY2(comp, "QLineEdit deveria ter QCompleter");

    auto* model = qobject_cast<QStringListModel*>(comp->model());
    QVERIFY(model);
    QCOMPARE(model->stringList(), QStringList({"Charizard", "Pikachu", "Pichu"}));
}

QTEST_MAIN(TestAbaPesquisaCompleter)
#include "test_aba_pesquisa_completer.moc"
