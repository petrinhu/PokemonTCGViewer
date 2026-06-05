// AUD-QA-3 / AUD-SEC-1: cripto de chaves de API com AES-256-GCM (AEAD) + PBKDF2.
// Cobre round-trip, não-vazamento de plaintext e DETECÇÃO DE ADULTERAÇÃO (o
// ganho do AEAD sobre o CBC anterior, que não autenticava o ciphertext).

#include "infraestrutura/seguranca/gerenciador_chaves.h"

#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

using infraestrutura::GerenciadorChaves;

class TestGerenciadorChaves : public QObject {
    Q_OBJECT
    QSqlDatabase m_db;

private slots:
    void init() {
        static int n = 0;
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                         QStringLiteral("gc_%1").arg(++n));
        m_db.setDatabaseName(QStringLiteral(":memory:"));
        QVERIFY(m_db.open());
    }
    void cleanup() {
        const QString nome = m_db.connectionName();
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(nome);
    }

    void roundTrip() {
        GerenciadorChaves gc(m_db);
        QVERIFY(gc.inicializar());
        QVERIFY(gc.salvarChave(QStringLiteral("limitless"),
                               QStringLiteral("minha-chave-secreta-123")));
        QCOMPARE(gc.recuperarChave(QStringLiteral("limitless")),
                 QStringLiteral("minha-chave-secreta-123"));
    }

    void cifradoNaoVazaPlaintext() {
        GerenciadorChaves gc(m_db);
        QVERIFY(gc.inicializar());
        QVERIFY(gc.salvarChave(QStringLiteral("limitless"),
                               QStringLiteral("abc123xyz")));
        QSqlQuery q(m_db);
        const QString sel = QStringLiteral(
            "SELECT dados_cifrados FROM chaves_api WHERE id_servico='limitless'");
        QVERIFY(q.exec(sel) && q.next());
        const QByteArray blob = q.value(0).toByteArray();
        QVERIFY(!blob.contains("abc123xyz"));   // não vaza plaintext
        QVERIFY(blob.size() >= 12 + 16);         // IV(12) + TAG(16) no mínimo
    }

    void adulteracaoEhDetectada() {
        GerenciadorChaves gc(m_db);
        QVERIFY(gc.inicializar());
        QVERIFY(gc.salvarChave(QStringLiteral("limitless"),
                               QStringLiteral("chave-original-aead")));

        QSqlQuery sel(m_db);
        const QString q_sel = QStringLiteral(
            "SELECT dados_cifrados FROM chaves_api WHERE id_servico='limitless'");
        QVERIFY(sel.exec(q_sel) && sel.next());
        QByteArray blob = sel.value(0).toByteArray();
        QVERIFY(blob.size() > 28);
        // Corrompe o último byte do ciphertext.
        blob[blob.size() - 1] = static_cast<char>(blob[blob.size() - 1] ^ 0xFF);

        QSqlQuery upd(m_db);
        const QString q_upd = QStringLiteral(
            "UPDATE chaves_api SET dados_cifrados=:d WHERE id_servico='limitless'");
        upd.prepare(q_upd);
        upd.bindValue(QStringLiteral(":d"), blob);
        QVERIFY(upd.exec());

        // GCM rejeita o tag inválido -> string vazia (não plaintext corrompido).
        QCOMPARE(gc.recuperarChave(QStringLiteral("limitless")), QString());
    }

    void chaveInexistenteRetornaVazio() {
        GerenciadorChaves gc(m_db);
        QVERIFY(gc.inicializar());
        QCOMPARE(gc.recuperarChave(QStringLiteral("naoexiste")), QString());
    }

    void removerChaveFunciona() {
        GerenciadorChaves gc(m_db);
        QVERIFY(gc.inicializar());
        QVERIFY(gc.salvarChave(QStringLiteral("scrydex"), QStringLiteral("k")));
        QVERIFY(gc.removerChave(QStringLiteral("scrydex")));
        QCOMPARE(gc.recuperarChave(QStringLiteral("scrydex")), QString());
    }
};

QTEST_GUILESS_MAIN(TestGerenciadorChaves)
#include "test_gerenciador_chaves.moc"
