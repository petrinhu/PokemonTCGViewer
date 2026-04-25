#include "repositorio_decks_sqlite.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

namespace infraestrutura {

RepositorioDecksSqlite::RepositorioDecksSqlite(QSqlDatabase db) : m_db(std::move(db)) {}

void RepositorioDecksSqlite::migrar() {
    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON");
    q.exec("CREATE TABLE IF NOT EXISTS decks ("
           " id TEXT PRIMARY KEY, nome TEXT NOT NULL,"
           " criado_em INTEGER NOT NULL, atualizado_em INTEGER NOT NULL,"
           " tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
           " pivots TEXT NOT NULL DEFAULT '')");
    // Migration aditiva: bancos existentes sem a coluna tamanho_alvo.
    // SQLite nao tem ADD COLUMN IF NOT EXISTS; ignorar erro de coluna duplicada.
    q.exec("ALTER TABLE decks ADD COLUMN tamanho_alvo INTEGER NOT NULL DEFAULT 60");
    // Migration aditiva F25.1: bancos existentes sem a coluna pivots.
    {
        QSqlQuery infoP(m_db);
        infoP.exec("PRAGMA table_info(decks)");
        bool tem_pivots = false;
        while (infoP.next()) {
            if (infoP.value(1).toString() == "pivots") { tem_pivots = true; break; }
        }
        if (!tem_pivots) {
            QSqlQuery alter(m_db);
            if (!alter.exec("ALTER TABLE decks ADD COLUMN pivots TEXT NOT NULL DEFAULT ''")) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar coluna pivots:"
                           << alter.lastError().text();
            }
        }
    }
    q.exec("CREATE TABLE IF NOT EXISTS deck_cartas ("
           " deck_id TEXT NOT NULL, carta_id_api TEXT NOT NULL,"
           " nome TEXT NOT NULL, set_ptcgo TEXT NOT NULL, numero TEXT NOT NULL,"
           " supertipo TEXT NOT NULL, subtipo_basic INTEGER NOT NULL DEFAULT 0,"
           " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0,"
           " quantidade INTEGER NOT NULL,"
           " PRIMARY KEY (deck_id, carta_id_api),"
           " FOREIGN KEY (deck_id) REFERENCES decks(id) ON DELETE CASCADE)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_deck_cartas_deck ON deck_cartas(deck_id)");
    // Migration aditiva F25.3: bancos existentes sem a coluna subtipo_ace_spec.
    {
        QSqlQuery infoA(m_db);
        infoA.exec("PRAGMA table_info(deck_cartas)");
        bool tem_ace = false;
        while (infoA.next()) {
            if (infoA.value(1).toString() == QStringLiteral("subtipo_ace_spec")) {
                tem_ace = true; break;
            }
        }
        if (!tem_ace) {
            QSqlQuery alter(m_db);
            const QString stmt = QStringLiteral(
                "ALTER TABLE deck_cartas ADD COLUMN subtipo_ace_spec INTEGER NOT NULL DEFAULT 0");
            if (!alter.exec(stmt)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar coluna subtipo_ace_spec:"
                           << alter.lastError().text();
            }
        }
    }
}

namespace {
bool inserirItens(QSqlDatabase& db, const dominio::Deck& deck) {
    QSqlQuery q(db);
    q.prepare("INSERT INTO deck_cartas (deck_id, carta_id_api, nome, set_ptcgo,"
              " numero, supertipo, subtipo_basic, subtipo_ace_spec, quantidade)"
              " VALUES (?,?,?,?,?,?,?,?,?)");
    for (const auto& it : deck.itens) {
        q.bindValue(0, deck.id);
        q.bindValue(1, it.carta_id_api);
        q.bindValue(2, it.nome);
        q.bindValue(3, it.set_ptcgo);
        q.bindValue(4, it.numero);
        q.bindValue(5, it.supertipo);
        q.bindValue(6, it.subtipo_basic ? 1 : 0);
        q.bindValue(7, it.subtipo_ace_spec ? 1 : 0);
        q.bindValue(8, it.quantidade);
        if (!q.exec()) {
            qWarning() << "RepositorioDecksSqlite::inserirItens erro:" << q.lastError().text();
            return false;
        }
    }
    return true;
}
} // anon

void RepositorioDecksSqlite::criar(const dominio::Deck& deck) {
    if (!m_db.transaction()) {
        qWarning() << "RepositorioDecksSqlite::criar transaction falhou:" << m_db.lastError().text();
        return;
    }

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO decks (id, nome, criado_em, atualizado_em, tamanho_alvo, pivots)"
              " VALUES (?,?,?,?,?,?)");
    q.bindValue(0, deck.id);
    q.bindValue(1, deck.nome);
    q.bindValue(2, deck.criado_em);
    q.bindValue(3, deck.atualizado_em);
    q.bindValue(4, deck.tamanho_alvo);
    q.bindValue(5, deck.pivots.isEmpty() ? QString("") : deck.pivots.join(","));
    if (!q.exec()) {
        qWarning() << "RepositorioDecksSqlite::criar INSERT decks:" << q.lastError().text();
        m_db.rollback();
        return;
    }

    if (!inserirItens(m_db, deck)) {
        m_db.rollback();
        return;
    }

    m_db.commit();
}

void RepositorioDecksSqlite::atualizar(const dominio::Deck& deck) {
    if (!m_db.transaction()) {
        qWarning() << "RepositorioDecksSqlite::atualizar transaction falhou:" << m_db.lastError().text();
        return;
    }

    QSqlQuery q(m_db);
    q.prepare("UPDATE decks SET nome=?, atualizado_em=?, tamanho_alvo=?, pivots=? WHERE id=?");
    q.bindValue(0, deck.nome);
    q.bindValue(1, deck.atualizado_em);
    q.bindValue(2, deck.tamanho_alvo);
    q.bindValue(3, deck.pivots.isEmpty() ? QString("") : deck.pivots.join(","));
    q.bindValue(4, deck.id);
    if (!q.exec()) {
        qWarning() << "RepositorioDecksSqlite::atualizar UPDATE decks:" << q.lastError().text();
        m_db.rollback();
        return;
    }

    q.prepare("DELETE FROM deck_cartas WHERE deck_id=?");
    q.bindValue(0, deck.id);
    if (!q.exec()) {
        qWarning() << "RepositorioDecksSqlite::atualizar DELETE deck_cartas:" << q.lastError().text();
        m_db.rollback();
        return;
    }

    if (!inserirItens(m_db, deck)) {
        m_db.rollback();
        return;
    }

    m_db.commit();
}

void RepositorioDecksSqlite::deletar(const QString& deck_id) {
    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON");
    q.prepare("DELETE FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    if (!q.exec()) {
        qWarning() << "RepositorioDecksSqlite::deletar erro:" << q.lastError().text();
    }
}

std::optional<dominio::Deck> RepositorioDecksSqlite::buscar(const QString& deck_id) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT id, nome, criado_em, atualizado_em, tamanho_alvo, pivots FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    if (!q.exec() || !q.next()) return std::nullopt;

    dominio::Deck d;
    d.id = q.value(0).toString();
    d.nome = q.value(1).toString();
    d.criado_em = q.value(2).toLongLong();
    d.atualizado_em = q.value(3).toLongLong();
    d.tamanho_alvo = q.value(4).toInt() > 0 ? q.value(4).toInt() : 60;
    {
        const QString csv = q.value(5).toString();
        d.pivots = csv.isEmpty() ? QStringList{} : csv.split(",", Qt::SkipEmptyParts);
    }

    QSqlQuery qi(m_db);
    qi.prepare("SELECT carta_id_api, nome, set_ptcgo, numero, supertipo,"
               " subtipo_basic, subtipo_ace_spec, quantidade"
               " FROM deck_cartas WHERE deck_id=?");
    qi.bindValue(0, deck_id);
    qi.exec();
    while (qi.next()) {
        dominio::DeckItem it;
        it.carta_id_api     = qi.value(0).toString();
        it.nome             = qi.value(1).toString();
        it.set_ptcgo        = qi.value(2).toString();
        it.numero           = qi.value(3).toString();
        it.supertipo        = qi.value(4).toString();
        it.subtipo_basic    = qi.value(5).toInt() != 0;
        it.subtipo_ace_spec = qi.value(6).toInt() != 0;
        it.quantidade       = qi.value(7).toInt();
        d.itens.append(it);
    }
    return d;
}

QVector<dominio::Deck> RepositorioDecksSqlite::listar() const {
    QVector<dominio::Deck> out;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, nome, criado_em, atualizado_em, tamanho_alvo, pivots FROM decks"
                " ORDER BY atualizado_em DESC"))
        return out;
    while (q.next()) {
        dominio::Deck d;
        d.id            = q.value(0).toString();
        d.nome          = q.value(1).toString();
        d.criado_em     = q.value(2).toLongLong();
        d.atualizado_em = q.value(3).toLongLong();
        d.tamanho_alvo  = q.value(4).toInt() > 0 ? q.value(4).toInt() : 60;
        {
            const QString csv = q.value(5).toString();
            d.pivots = csv.isEmpty() ? QStringList{} : csv.split(",", Qt::SkipEmptyParts);
        }

        // Carregar itens para que a contagem de cartas seja correta na listagem
        QSqlQuery qi(m_db);
        qi.prepare("SELECT carta_id_api, nome, set_ptcgo, numero, supertipo,"
                   " subtipo_basic, subtipo_ace_spec, quantidade"
                   " FROM deck_cartas WHERE deck_id=?");
        qi.bindValue(0, d.id);
        qi.exec();
        while (qi.next()) {
            dominio::DeckItem it;
            it.carta_id_api     = qi.value(0).toString();
            it.nome             = qi.value(1).toString();
            it.set_ptcgo        = qi.value(2).toString();
            it.numero           = qi.value(3).toString();
            it.supertipo        = qi.value(4).toString();
            it.subtipo_basic    = qi.value(5).toInt() != 0;
            it.subtipo_ace_spec = qi.value(6).toInt() != 0;
            it.quantidade       = qi.value(7).toInt();
            d.itens.append(it);
        }
        out.append(d);
    }
    return out;
}

} // namespace infraestrutura
