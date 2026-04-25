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
    void subtipoTrainerRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaSubtipoTrainer();
    void jogadorRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaJogador();
    void regulationMarkRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaRegulationMark();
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

// F26 — subtipo_trainer deve sobreviver round-trip SQLite
void TestRepositorioDecksSqlite::subtipoTrainerRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    dominio::Deck d; d.id = "d1"; d.nome = "Trainer mix";
    d.criado_em = d.atualizado_em = 1700000000000;

    dominio::DeckItem sup; sup.carta_id_api = "obf-186"; sup.nome = "Arven";
    sup.set_ptcgo = "OBF"; sup.numero = "186"; sup.supertipo = "Trainer";
    sup.subtipo_trainer = "Supporter"; sup.quantidade = 4;
    dominio::DeckItem item; item.carta_id_api = "pal-205"; item.nome = "Ultra Ball";
    item.set_ptcgo = "PAL"; item.numero = "205"; item.supertipo = "Trainer";
    item.subtipo_trainer = "Item"; item.quantidade = 4;
    dominio::DeckItem stad; stad.carta_id_api = "sit-156"; stad.nome = "Path to the Peak";
    stad.set_ptcgo = "SIT"; stad.numero = "156"; stad.supertipo = "Trainer";
    stad.subtipo_trainer = "Stadium"; stad.quantidade = 2;
    dominio::DeckItem tool; tool.carta_id_api = "lor-196"; tool.nome = "Forest Seal Stone";
    tool.set_ptcgo = "LOR"; tool.numero = "196"; tool.supertipo = "Trainer";
    tool.subtipo_trainer = "Tool"; tool.quantidade = 1;
    d.itens << sup << item << stad << tool;

    repo.criar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens.size(), 4);
    QCOMPARE(lido->itens[0].subtipo_trainer, QStringLiteral("Supporter"));
    QCOMPARE(lido->itens[1].subtipo_trainer, QStringLiteral("Item"));
    QCOMPARE(lido->itens[2].subtipo_trainer, QStringLiteral("Stadium"));
    QCOMPARE(lido->itens[3].subtipo_trainer, QStringLiteral("Tool"));
}

void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaSubtipoTrainer() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);

    // Cria esquema "antigo" pré-F26 (sem subtipo_trainer)
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(deck_cartas)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("subtipo_trainer")) { tem = true; break; }
    }
    QVERIFY(tem);
}

// F26 — campo jogador deve sobreviver round-trip SQLite
void TestRepositorioDecksSqlite::jogadorRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    auto d = deckPequeno("d1", "Pikachu Box");
    d.jogador = "Ash Ketchum";
    repo.criar(d);

    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->jogador, QStringLiteral("Ash Ketchum"));
}

void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaJogador() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(decks)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("jogador")) { tem = true; break; }
    }
    QVERIFY(tem);
}

// F26 — regulation_mark deve sobreviver round-trip SQLite
void TestRepositorioDecksSqlite::regulationMarkRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    dominio::Deck d; d.id = "d1"; d.nome = "Marks";
    d.criado_em = d.atualizado_em = 1700000000000;
    dominio::DeckItem it; it.carta_id_api = "obf-125"; it.nome = "Charizard ex";
    it.set_ptcgo = "OBF"; it.numero = "125"; it.supertipo = "Pokémon";
    it.regulation_mark = "H"; it.quantidade = 4;
    d.itens << it;

    repo.criar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens[0].regulation_mark, QStringLiteral("H"));
}

void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaRegulationMark() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(deck_cartas)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("regulation_mark")) { tem = true; break; }
    }
    QVERIFY(tem);
}

QTEST_MAIN(TestRepositorioDecksSqlite)
#include "test_repositorio_decks_sqlite.moc"
