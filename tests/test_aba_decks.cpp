#include "apresentacao/widgets/aba_decks.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"

#include <QTest>
#include <QObject>
#include <memory>

namespace {

class RepoFake : public dominio::IRepositorioDecks {
public:
    QVector<dominio::Deck> store;
    void migrar() override {}
    void criar(const dominio::Deck& d) override { store.append(d); }
    void atualizar(const dominio::Deck&) override {}
    void deletar(const QString& id) override {
        for (int i = 0; i < store.size(); ++i)
            if (store[i].id == id) { store.removeAt(i); return; }
    }
    std::optional<dominio::Deck> buscar(const QString& id) const override {
        for (const auto& d : store) if (d.id == id) return d;
        return std::nullopt;
    }
    QVector<dominio::Deck> listar() const override { return store; }
};

class SerFake : public dominio::ISerializadorPtcgl {
public:
    QString emitir(const dominio::Deck&) const override { return ""; }
    dominio::ResultadoParsePtcgl parsear(const QString&) const override {
        dominio::Deck d; d.id = "novo"; d.nome = "Importado"; return d;
    }
};

} // anon

class TestAbaDecks : public QObject {
    Q_OBJECT
private slots:
    void clicarNovoDeck_chamaCriarERefresh();
};

void TestAbaDecks::clicarNovoDeck_chamaCriarERefresh() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    apresentacao::AbaDecks aba(repo, ser);

    aba.simularNovoDeck();
    QCOMPARE(repo->store.size(), 1);
    QVERIFY(!repo->store[0].id.isEmpty());
}

QTEST_MAIN(TestAbaDecks)
#include "test_aba_decks.moc"
