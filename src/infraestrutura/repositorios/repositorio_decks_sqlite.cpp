#include "repositorio_decks_sqlite.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

namespace infraestrutura {

RepositorioDecksSqlite::RepositorioDecksSqlite(QSqlDatabase db) : m_db(std::move(db)) {}

void RepositorioDecksSqlite::migrar() {
    QSqlQuery q(m_db);
    {
        const QString stmt = QStringLiteral("PRAGMA foreign_keys = ON");
        q.exec(stmt);
    }
    {
        const QString stmt = QStringLiteral(
            "CREATE TABLE IF NOT EXISTS decks ("
            " id TEXT PRIMARY KEY, nome TEXT NOT NULL,"
            " criado_em INTEGER NOT NULL, atualizado_em INTEGER NOT NULL,"
            " tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
            " pivots TEXT NOT NULL DEFAULT '',"
            " jogador TEXT NOT NULL DEFAULT '')");
        q.exec(stmt);
    }
    // Migration aditiva: bancos existentes sem a coluna tamanho_alvo.
    // SQLite nao tem ADD COLUMN IF NOT EXISTS; ignorar erro de coluna duplicada.
    {
        const QString stmt = QStringLiteral(
            "ALTER TABLE decks ADD COLUMN tamanho_alvo INTEGER NOT NULL DEFAULT 60");
        q.exec(stmt);
    }
    // Migration aditiva F25.1: bancos existentes sem a coluna pivots.
    {
        QSqlQuery infoP(m_db);
        const QString stmtInfoP = QStringLiteral("PRAGMA table_info(decks)");
        infoP.exec(stmtInfoP);
        bool tem_pivots = false;
        while (infoP.next()) {
            if (infoP.value(1).toString() == "pivots") { tem_pivots = true; break; }
        }
        if (!tem_pivots) {
            QSqlQuery alter(m_db);
            const QString stmtAlter = QStringLiteral(
                "ALTER TABLE decks ADD COLUMN pivots TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlter)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar coluna pivots:"
                           << alter.lastError().text();
            }
        }
    }
    // Migration aditiva F26: bancos existentes sem a coluna jogador.
    {
        QSqlQuery infoJ(m_db);
        const QString stmtInfoJ = QStringLiteral("PRAGMA table_info(decks)");
        infoJ.exec(stmtInfoJ);
        bool tem_j = false;
        while (infoJ.next()) {
            if (infoJ.value(1).toString() == QStringLiteral("jogador")) {
                tem_j = true; break;
            }
        }
        if (!tem_j) {
            QSqlQuery alter(m_db);
            const QString stmtAlterJ = QStringLiteral(
                "ALTER TABLE decks ADD COLUMN jogador TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterJ)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar jogador:"
                           << alter.lastError().text();
            }
        }
    }
    {
        const QString stmt = QStringLiteral(
            "CREATE TABLE IF NOT EXISTS deck_cartas ("
            " deck_id TEXT NOT NULL, carta_id_api TEXT NOT NULL,"
            " nome TEXT NOT NULL, set_ptcgo TEXT NOT NULL, numero TEXT NOT NULL,"
            " supertipo TEXT NOT NULL, subtipo_basic INTEGER NOT NULL DEFAULT 0,"
            " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0,"
            " subtipo_trainer TEXT NOT NULL DEFAULT '',"
            " regulation_mark TEXT NOT NULL DEFAULT '',"
            " quantidade INTEGER NOT NULL,"
            " PRIMARY KEY (deck_id, carta_id_api),"
            " FOREIGN KEY (deck_id) REFERENCES decks(id) ON DELETE CASCADE)");
        q.exec(stmt);
    }
    {
        const QString stmt = QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_deck_cartas_deck ON deck_cartas(deck_id)");
        q.exec(stmt);
    }
    // Migration aditiva F25.3: bancos existentes sem a coluna subtipo_ace_spec.
    {
        QSqlQuery infoA(m_db);
        const QString stmtInfoA = QStringLiteral("PRAGMA table_info(deck_cartas)");
        infoA.exec(stmtInfoA);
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
    // Migration aditiva F26: bancos existentes sem a coluna subtipo_trainer.
    {
        QSqlQuery infoSt(m_db);
        const QString stmtInfoSt = QStringLiteral("PRAGMA table_info(deck_cartas)");
        infoSt.exec(stmtInfoSt);
        bool tem_st = false;
        while (infoSt.next()) {
            if (infoSt.value(1).toString() == QStringLiteral("subtipo_trainer")) {
                tem_st = true; break;
            }
        }
        if (!tem_st) {
            QSqlQuery alter(m_db);
            const QString stmtAlterSt = QStringLiteral(
                "ALTER TABLE deck_cartas ADD COLUMN subtipo_trainer TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterSt)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar subtipo_trainer:"
                           << alter.lastError().text();
            }
        }
    }
    // Migration aditiva F26: bancos existentes sem a coluna regulation_mark.
    {
        QSqlQuery infoR(m_db);
        const QString stmtInfoR = QStringLiteral("PRAGMA table_info(deck_cartas)");
        infoR.exec(stmtInfoR);
        bool tem_r = false;
        while (infoR.next()) {
            if (infoR.value(1).toString() == QStringLiteral("regulation_mark")) {
                tem_r = true; break;
            }
        }
        if (!tem_r) {
            QSqlQuery alter(m_db);
            const QString stmtAlterR = QStringLiteral(
                "ALTER TABLE deck_cartas ADD COLUMN regulation_mark TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterR)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar regulation_mark:"
                           << alter.lastError().text();
            }
        }
    }
}

namespace {
bool inserirItens(QSqlDatabase& db, const dominio::Deck& deck) {
    QSqlQuery q(db);
    q.prepare("INSERT INTO deck_cartas (deck_id, carta_id_api, nome, set_ptcgo,"
              " numero, supertipo, subtipo_basic, subtipo_ace_spec, subtipo_trainer,"
              " regulation_mark, quantidade)"
              " VALUES (?,?,?,?,?,?,?,?,?,?,?)");
    for (const auto& it : deck.itens) {
        q.bindValue(0, deck.id);
        q.bindValue(1, it.carta_id_api);
        q.bindValue(2, it.nome);
        q.bindValue(3, it.set_ptcgo);
        q.bindValue(4, it.numero);
        q.bindValue(5, it.supertipo);
        q.bindValue(6, it.subtipo_basic ? 1 : 0);
        q.bindValue(7, it.subtipo_ace_spec ? 1 : 0);
        q.bindValue(8, it.subtipo_trainer.isNull() ? QString("") : it.subtipo_trainer);
        q.bindValue(9, it.regulation_mark.isNull() ? QString("") : it.regulation_mark);
        q.bindValue(10, it.quantidade);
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
    q.prepare("INSERT INTO decks (id, nome, criado_em, atualizado_em, tamanho_alvo, pivots, jogador)"
              " VALUES (?,?,?,?,?,?,?)");
    q.bindValue(0, deck.id);
    q.bindValue(1, deck.nome);
    q.bindValue(2, deck.criado_em);
    q.bindValue(3, deck.atualizado_em);
    q.bindValue(4, deck.tamanho_alvo);
    q.bindValue(5, deck.pivots.isEmpty() ? QString("") : deck.pivots.join(","));
    q.bindValue(6, deck.jogador.isNull() ? QString("") : deck.jogador);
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
    q.prepare("UPDATE decks SET nome=?, atualizado_em=?, tamanho_alvo=?, pivots=?, jogador=? WHERE id=?");
    q.bindValue(0, deck.nome);
    q.bindValue(1, deck.atualizado_em);
    q.bindValue(2, deck.tamanho_alvo);
    q.bindValue(3, deck.pivots.isEmpty() ? QString("") : deck.pivots.join(","));
    q.bindValue(4, deck.jogador.isNull() ? QString("") : deck.jogador);
    q.bindValue(5, deck.id);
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
    {
        const QString stmt = QStringLiteral("PRAGMA foreign_keys = ON");
        q.exec(stmt);
    }
    q.prepare("DELETE FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    if (!q.exec()) {
        qWarning() << "RepositorioDecksSqlite::deletar erro:" << q.lastError().text();
    }
}

std::optional<dominio::Deck> RepositorioDecksSqlite::buscar(const QString& deck_id) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT id, nome, criado_em, atualizado_em, tamanho_alvo, pivots, jogador"
              " FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    if (!q.exec() || !q.next()) return std::nullopt;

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
    d.jogador = q.value(6).toString();

    QSqlQuery qi(m_db);
    qi.prepare("SELECT carta_id_api, nome, set_ptcgo, numero, supertipo,"
               " subtipo_basic, subtipo_ace_spec, subtipo_trainer, regulation_mark, quantidade"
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
        it.subtipo_trainer  = qi.value(7).toString();
        it.regulation_mark  = qi.value(8).toString();
        it.quantidade       = qi.value(9).toInt();
        d.itens.append(it);
    }
    return d;
}

QVector<dominio::Deck> RepositorioDecksSqlite::listar() const {
    QVector<dominio::Deck> out;
    QSqlQuery q(m_db);
    {
        const QString stmt = QStringLiteral(
            "SELECT id, nome, criado_em, atualizado_em, tamanho_alvo, pivots, jogador"
            " FROM decks ORDER BY atualizado_em DESC");
        if (!q.exec(stmt))
            return out;
    }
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
        d.jogador = q.value(6).toString();

        // Carregar itens para que a contagem de cartas seja correta na listagem
        QSqlQuery qi(m_db);
        qi.prepare("SELECT carta_id_api, nome, set_ptcgo, numero, supertipo,"
                   " subtipo_basic, subtipo_ace_spec, subtipo_trainer, regulation_mark, quantidade"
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
            it.subtipo_trainer  = qi.value(7).toString();
            it.regulation_mark  = qi.value(8).toString();
            it.quantidade       = qi.value(9).toInt();
            d.itens.append(it);
        }
        out.append(d);
    }
    return out;
}

} // namespace infraestrutura
