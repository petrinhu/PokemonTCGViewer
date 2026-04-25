#include "infraestrutura/repositorios/repositorio_decks_sqlite.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QObject>

namespace {
dominio::Deck deckPequeno(const QString& id, const QString& nome) {
    dominio::Deck d; d.id = id; d.nome = nome;
    d.criado_em = d.atualizado_em = 1700000000000;
    dominio::DeckItem it;
    it.carta_id_api = "pal-191"; it.nome = "Pikachu ex";
    it.set_ptcgo = "PAL"; it.numero = "191";
    it.supertipo = "Pokémon"; it.subtipo_basic = false; it.quantidade = 4;
    d.itens << it;
    return d;
}
} // anon

class TestRepositorioDecksSqlite : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();
    void criar_deck_persisteELista();
    void atualizar_substituiItens();
    void deletar_remove_emCascata();
    void migrar_idempotente();
    void tamanho_alvo_persiste();
    void tamanho_alvo_atualiza();
    void migrationAditivaIdempotenteAdicionaColunaPivots();
    void pivotsRoundTripPreservaOrdem();
    void pivotsVazioAoCriarDeck();
    void aceSpecRoundTripPreservaFlag();
    void migrationAditivaAdicionaColunaAceSpec();
private:
    QSqlDatabase m_db;
};

void TestRepositorioDecksSqlite::initTestCase() {
    m_db = QSqlDatabase::addDatabase("QSQLITE", "test_decks");
    m_db.setDatabaseName(":memory:");
    QVERIFY(m_db.open());
}
void TestRepositorioDecksSqlite::cleanup() {
    QSqlQuery q(m_db);
    q.exec("DROP TABLE IF EXISTS deck_cartas");
    q.exec("DROP TABLE IF EXISTS decks");
}
void TestRepositorioDecksSqlite::criar_deck_persisteELista() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.criar(deckPequeno("d1", "Pikachu Box"));
    const auto lista = repo.listar();
    QCOMPARE(lista.size(), 1);
    QCOMPARE(lista[0].nome, QStringLiteral("Pikachu Box"));
}
void TestRepositorioDecksSqlite::atualizar_substituiItens() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    auto d = deckPequeno("d1", "X");
    repo.criar(d);
    d.itens[0].quantidade = 2;
    repo.atualizar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens[0].quantidade, 2);
}
void TestRepositorioDecksSqlite::deletar_remove_emCascata() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.criar(deckPequeno("d1", "X"));
    repo.deletar("d1");
    QVERIFY(!repo.buscar("d1").has_value());
    QSqlQuery q(m_db);
    q.exec("SELECT COUNT(*) FROM deck_cartas WHERE deck_id='d1'");
    QVERIFY(q.next()); QCOMPARE(q.value(0).toInt(), 0);
}
void TestRepositorioDecksSqlite::migrar_idempotente() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.migrar();
    QVERIFY(true);
}

void TestRepositorioDecksSqlite::tamanho_alvo_persiste() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    auto d = deckPequeno("d1", "Casual");
    d.tamanho_alvo = 40;
    repo.criar(d);
    const auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->tamanho_alvo, 40);
}

void TestRepositorioDecksSqlite::tamanho_alvo_atualiza() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    auto d = deckPequeno("d1", "Casual");
    d.tamanho_alvo = 40;
    repo.criar(d);
    d.tamanho_alvo = 80;
    repo.atualizar(d);
    const auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->tamanho_alvo, 80);
}

void TestRepositorioDecksSqlite::migrationAditivaIdempotenteAdicionaColunaPivots() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QString db_path = tmp.path() + "/decks_mig.db";

    {
        QSqlDatabase db1 = QSqlDatabase::addDatabase("QSQLITE", "test_mig1");
        db1.setDatabaseName(db_path);
        QVERIFY(db1.open());
        {
            infraestrutura::RepositorioDecksSqlite repo(db1);
            repo.migrar();
        }
        db1.close();
    }
    QSqlDatabase::removeDatabase("test_mig1");

    bool encontrou = false;
    {
        QSqlDatabase db2 = QSqlDatabase::addDatabase("QSQLITE", "test_mig2");
        db2.setDatabaseName(db_path);
        QVERIFY(db2.open());
        {
            infraestrutura::RepositorioDecksSqlite repo2(db2);
            repo2.migrar();
        }
        QSqlQuery q(db2);
        QVERIFY(q.exec("PRAGMA table_info(decks)"));
        while (q.next()) {
            if (q.value(1).toString() == "pivots") { encontrou = true; break; }
        }
        db2.close();
    }
    QSqlDatabase::removeDatabase("test_mig2");
    QVERIFY2(encontrou, "coluna 'pivots' deveria existir apos migration");
}

void TestRepositorioDecksSqlite::pivotsRoundTripPreservaOrdem() {
    QTemporaryDir tmp;
    const QString db_path = tmp.path() + "/decks_rt.db";

    dominio::Deck d;
    d.id = "x1";
    d.nome = "Com pivots";
    d.criado_em = 1;
    d.atualizado_em = 1;
    d.pivots = QStringList{ "sv2-191", "tef-205", "obf-080" };

    std::optional<dominio::Deck> recuperado;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "test_rt");
        db.setDatabaseName(db_path);
        QVERIFY(db.open());
        {
            infraestrutura::RepositorioDecksSqlite repo(db);
            repo.migrar();
            repo.criar(d);
            recuperado = repo.buscar("x1");
        }
        db.close();
    }
    QSqlDatabase::removeDatabase("test_rt");

    QVERIFY(recuperado.has_value());
    QCOMPARE(recuperado->pivots, d.pivots);
}

void TestRepositorioDecksSqlite::pivotsVazioAoCriarDeck() {
    QTemporaryDir tmp;
    const QString db_path = tmp.path() + "/decks_vz.db";

    std::optional<dominio::Deck> recuperado;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "test_vz");
        db.setDatabaseName(db_path);
        QVERIFY(db.open());
        {
            infraestrutura::RepositorioDecksSqlite repo(db);
            repo.migrar();
            dominio::Deck d;
            d.id = "vazio";
            d.nome = "Sem pivots";
            repo.criar(d);
            recuperado = repo.buscar("vazio");
        }
        db.close();
    }
    QSqlDatabase::removeDatabase("test_vz");

    QVERIFY(recuperado.has_value());
    QVERIFY(recuperado->pivots.isEmpty());
}

// F25.3 — flag subtipo_ace_spec deve sobreviver round-trip SQLite
void TestRepositorioDecksSqlite::aceSpecRoundTripPreservaFlag() {
    QTemporaryDir tmp;
    const QString db_path = tmp.path() + "/decks_ace.db";

    std::optional<dominio::Deck> recuperado;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "test_ace");
        db.setDatabaseName(db_path);
        QVERIFY(db.open());
        infraestrutura::RepositorioDecksSqlite repo(db);
        repo.migrar();
        dominio::Deck d;
        d.id = "ace_deck"; d.nome = "Com ACE SPEC";
        d.criado_em = d.atualizado_em = 1700000000000;
        dominio::DeckItem ace;
        ace.carta_id_api = "svi-189"; ace.nome = "Maximum Belt";
        ace.set_ptcgo = "SVI"; ace.numero = "189";
        ace.supertipo = "Trainer"; ace.subtipo_basic = false;
        ace.subtipo_ace_spec = true; ace.quantidade = 1;
        d.itens << ace;
        repo.criar(d);
        recuperado = repo.buscar("ace_deck");
        db.close();
    }
    QSqlDatabase::removeDatabase("test_ace");

    QVERIFY(recuperado.has_value());
    QCOMPARE(recuperado->itens.size(), 1);
    QVERIFY2(recuperado->itens[0].subtipo_ace_spec,
             "flag ACE SPEC deve persistir e voltar true depois de buscar()");
}

void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaAceSpec() {
    QTemporaryDir tmp;
    const QString db_path = tmp.path() + "/decks_acemig.db";

    {
        QSqlDatabase db1 = QSqlDatabase::addDatabase("QSQLITE", "test_acemig1");
        db1.setDatabaseName(db_path);
        QVERIFY(db1.open());
        infraestrutura::RepositorioDecksSqlite repo(db1);
        repo.migrar();
        db1.close();
    }
    QSqlDatabase::removeDatabase("test_acemig1");

    bool encontrou = false;
    {
        QSqlDatabase db2 = QSqlDatabase::addDatabase("QSQLITE", "test_acemig2");
        db2.setDatabaseName(db_path);
        QVERIFY(db2.open());
        infraestrutura::RepositorioDecksSqlite repo2(db2);
        repo2.migrar();
        QSqlQuery q(db2);
        QVERIFY(q.exec("PRAGMA table_info(deck_cartas)"));
        while (q.next()) {
            if (q.value(1).toString() == "subtipo_ace_spec") { encontrou = true; break; }
        }
        db2.close();
    }
    QSqlDatabase::removeDatabase("test_acemig2");
    QVERIFY2(encontrou, "coluna 'subtipo_ace_spec' deveria existir apos migration");
}

QTEST_MAIN(TestRepositorioDecksSqlite)
#include "test_repositorio_decks_sqlite.moc"
