#include "apresentacao/widgets/aba_decks.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_importador_limitless.h"

#include <QTest>
#include <QObject>
#include <memory>

namespace {

class RepoFake : public dominio::IRepositorioDecks {
public:
    QVector<dominio::Deck> store;
    int qtdDeletar{0};

    void criar(const dominio::Deck& d) override { store.append(d); }
    void atualizar(const dominio::Deck&) override {}
    void deletar(const QString& id) override {
        ++qtdDeletar;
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
    int qtdEmitir{0};

    QString emitir(const dominio::Deck&) const override {
        ++(const_cast<SerFake*>(this)->qtdEmitir);
        return "lista-fake";
    }
    dominio::ResultadoParsePtcgl parsear(const QString&) const override {
        dominio::Deck d; d.id = "novo"; d.nome = "Importado"; return d;
    }
};

class ImportadorFake : public dominio::IImportadorLimitless {
public:
    void importar(const QString&,
                  std::function<void(dominio::ResultadoParsePtcgl)>) override {}
};

// Cria um deck no repo e retorna seu id
QString criarDeckFake(RepoFake& repo, const QString& nome = "Deck Teste") {
    dominio::Deck d;
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.nome          = nome;
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    repo.store.append(d);
    return d.id;
}

} // anon

class TestAbaDecks : public QObject {
    Q_OBJECT
private slots:
    void clicarNovoDeck_chamaCriarERefresh();
    void duplicarDeck_criaCopiaComNomeNovo();
    void deletarDeck_removeDoRepositorio();
    void exportarDeck_chamaSerializador();
};

void TestAbaDecks::clicarNovoDeck_chamaCriarERefresh() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    aba.simularNovoDeck();
    QCOMPARE(repo->store.size(), 1);
    QVERIFY(!repo->store[0].id.isEmpty());
}

void TestAbaDecks::duplicarDeck_criaCopiaComNomeNovo() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    const QString id = criarDeckFake(*repo, "Meu Deck");
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    aba.simularDuplicarDeck(id);

    // deve haver 2 decks no repo: o original + a cópia
    QCOMPARE(repo->store.size(), 2);
    // a cópia tem nome com sufixo
    bool encontrou_copia = false;
    for (const auto& d : repo->store)
        if (d.nome == "Meu Deck (cópia)") { encontrou_copia = true; break; }
    QVERIFY(encontrou_copia);
    // ids distintos
    QVERIFY(repo->store[0].id != repo->store[1].id);
}

void TestAbaDecks::deletarDeck_removeDoRepositorio() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    const QString id = criarDeckFake(*repo);
    QCOMPARE(repo->store.size(), 1);
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    aba.simularDeletarDeck(id);

    QCOMPARE(repo->store.size(), 0);
    QCOMPARE(repo->qtdDeletar, 1);
}

void TestAbaDecks::exportarDeck_chamaSerializador() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    const QString id = criarDeckFake(*repo);
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    QCOMPARE(ser->qtdEmitir, 0);
    aba.simularExportarDeck(id);
    QCOMPARE(ser->qtdEmitir, 1);
}

QTEST_MAIN(TestAbaDecks)
#include "test_aba_decks.moc"
