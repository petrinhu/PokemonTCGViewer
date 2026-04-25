#include "infraestrutura/repositorios/repositorio_decks_sqlite.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QSqlDatabase>
#include <QSqlQuery>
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

QTEST_MAIN(TestRepositorioDecksSqlite)
#include "test_repositorio_decks_sqlite.moc"
