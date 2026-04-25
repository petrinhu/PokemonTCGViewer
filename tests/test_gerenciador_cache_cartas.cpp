#include "infraestrutura/cache/gerenciador_cache_cartas.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QObject>

// Schema minimo necessario para GerenciadorCacheCartas funcionar em memoria.
// Espelha o subset criado por GerenciadorBancoDados::criarSchema().
static void criarSchemaTeste(QSqlDatabase& db)
{
    QSqlQuery q(db);
    q.exec("CREATE TABLE IF NOT EXISTS cache_cartas ("
           "  id            TEXT PRIMARY KEY,"
           "  json_dados    TEXT NOT NULL,"
           "  fonte_api     TEXT NOT NULL,"
           "  atualizado_em INTEGER NOT NULL,"
           "  colecao_ptcgo TEXT,"
           "  numero        TEXT"
           ")");
    q.exec("CREATE INDEX IF NOT EXISTS idx_cache_cartas_set_num"
           " ON cache_cartas(colecao_ptcgo, numero)");
    q.exec("CREATE TABLE IF NOT EXISTS cache_imagens ("
           "  url           TEXT PRIMARY KEY,"
           "  dados         BLOB NOT NULL,"
           "  atualizado_em INTEGER NOT NULL"
           ")");
}

namespace {
dominio::CartaPokemon cartaTeste()
{
    dominio::CartaPokemon c;
    c.id             = "pal-191";
    c.nome           = "Pikachu ex";
    c.numero         = "191";
    c.colecao_ptcgo  = "PAL";
    c.colecao_id     = "pal";
    c.colecao_nome   = "Paldea Evolved";
    c.supertipo      = "Pokemon";
    c.fonte_api      = "tcgdex";
    return c;
}
} // anon

class TestGerenciadorCacheCartas : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();
    void salvar_e_recuperarPorId();
    void recuperarPorSetNum_hit();
    void recuperarPorSetNum_numInexistente_retornaNullopt();
    void recuperarPorSetNum_setInexistente_retornaNullopt();
private:
    QSqlDatabase m_db;
};

void TestGerenciadorCacheCartas::initTestCase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE", "test_cache");
    m_db.setDatabaseName(":memory:");
    QVERIFY(m_db.open());
    criarSchemaTeste(m_db);
}

void TestGerenciadorCacheCartas::cleanup()
{
    QSqlQuery q(m_db);
    q.exec("DELETE FROM cache_cartas");
    q.exec("DELETE FROM cache_imagens");
}

void TestGerenciadorCacheCartas::salvar_e_recuperarPorId()
{
    infraestrutura::GerenciadorCacheCartas cache(m_db);
    const auto c = cartaTeste();
    QVERIFY(cache.salvarCarta(c));
    const auto rec = cache.recuperarCarta(c.id);
    QVERIFY(rec.has_value());
    QCOMPARE(rec->id, c.id);
    QCOMPARE(rec->nome, c.nome);
    QCOMPARE(rec->colecao_ptcgo, c.colecao_ptcgo);
}

void TestGerenciadorCacheCartas::recuperarPorSetNum_hit()
{
    infraestrutura::GerenciadorCacheCartas cache(m_db);
    const auto c = cartaTeste();
    QVERIFY(cache.salvarCarta(c));

    const auto rec = cache.recuperarCartaPorSetNum("PAL", "191");
    QVERIFY(rec.has_value());
    QCOMPARE(rec->id, QStringLiteral("pal-191"));
    QCOMPARE(rec->colecao_ptcgo, QStringLiteral("PAL"));
    QCOMPARE(rec->numero, QStringLiteral("191"));
}

void TestGerenciadorCacheCartas::recuperarPorSetNum_numInexistente_retornaNullopt()
{
    infraestrutura::GerenciadorCacheCartas cache(m_db);
    QVERIFY(cache.salvarCarta(cartaTeste()));

    const auto rec = cache.recuperarCartaPorSetNum("PAL", "999");
    QVERIFY(!rec.has_value());
}

void TestGerenciadorCacheCartas::recuperarPorSetNum_setInexistente_retornaNullopt()
{
    infraestrutura::GerenciadorCacheCartas cache(m_db);
    QVERIFY(cache.salvarCarta(cartaTeste()));

    const auto rec = cache.recuperarCartaPorSetNum("XYZ", "191");
    QVERIFY(!rec.has_value());
}

QTEST_MAIN(TestGerenciadorCacheCartas)
#include "test_gerenciador_cache_cartas.moc"
