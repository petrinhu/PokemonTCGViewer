#include "apresentacao/widgets/aba_decks.h"
#include "apresentacao/configuracoes/chaves_settings.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_importador_limitless.h"

#include <QTest>
#include <QObject>
#include <QSettings>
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
    void aoMostrarAba_recarregaListaDeRepoExterno();
    void clicarBotaoDeletar_comSelecao_removeDoRepo();
    void clicarBotaoDeletar_semSelecao_naoFaz();
    void toggleGrade_persisteEmQSettings();
    void toggleLista_restauraVisualizacaoLista();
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

void TestAbaDecks::clicarBotaoDeletar_comSelecao_removeDoRepo() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    const QString id = criarDeckFake(*repo, "Para deletar");
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    aba.simularSelecionar(id);
    aba.simularClicarBotaoDeletar();

    QCOMPARE(repo->store.size(), 0);
    QCOMPARE(repo->qtdDeletar, 1);
}

void TestAbaDecks::clicarBotaoDeletar_semSelecao_naoFaz() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    criarDeckFake(*repo);
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    // Sem chamar simularSelecionar — nada selecionado
    aba.simularClicarBotaoDeletar();

    QCOMPARE(repo->store.size(), 1);
    QCOMPARE(repo->qtdDeletar, 0);
}

// Bug: deck criado fora da AbaDecks (ex: pelo botão "+ Adicionar a deck"
// na ficha de carta) não aparecia na lista até reiniciar o app, porque
// AbaDecks só recarregava nos seus próprios slots. Garante que ao ser
// exibida, a aba lê o repositório novamente.
void TestAbaDecks::aoMostrarAba_recarregaListaDeRepoExterno() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    apresentacao::AbaDecks aba(repo, ser, std::make_shared<ImportadorFake>());

    // Estado inicial: lista vazia
    QCOMPARE(aba.tamanhoLista(), 0);

    // Outro fluxo (ex: DialogoEscolherDeck) cria um deck direto no repo
    criarDeckFake(*repo, "Deck criado fora");

    // Simula a exibição da aba (showEvent)
    aba.simularExibicao();

    // Aba deve refletir o deck recém-criado
    QCOMPARE(aba.tamanhoLista(), 1);
}

void TestAbaDecks::toggleGrade_persisteEmQSettings() {
    QSettings().remove(cfg::DECKS_VISUALIZACAO);
    auto repo = std::make_shared<RepoFake>();
    apresentacao::AbaDecks aba(repo, nullptr);
    QCOMPARE(aba.modoVisualizacaoAtual(), QStringLiteral("lista"));

    aba.simularAlternarModo();

    QCOMPARE(aba.modoVisualizacaoAtual(), QStringLiteral("grade"));
    QSettings s;
    QCOMPARE(s.value(cfg::DECKS_VISUALIZACAO).toString(), QStringLiteral("grade"));
}

void TestAbaDecks::toggleLista_restauraVisualizacaoLista() {
    QSettings().setValue(cfg::DECKS_VISUALIZACAO, QStringLiteral("grade"));
    auto repo = std::make_shared<RepoFake>();
    apresentacao::AbaDecks aba(repo, nullptr);
    QCOMPARE(aba.modoVisualizacaoAtual(), QStringLiteral("grade"));

    aba.simularAlternarModo();

    QCOMPARE(aba.modoVisualizacaoAtual(), QStringLiteral("lista"));
}

QTEST_MAIN(TestAbaDecks)
#include "test_aba_decks.moc"
