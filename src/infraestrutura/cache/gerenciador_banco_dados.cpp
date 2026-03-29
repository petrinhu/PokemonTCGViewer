#include "gerenciador_banco_dados.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

namespace infraestrutura {

GerenciadorBancoDados::GerenciadorBancoDados()
    : m_banco(QSqlDatabase::addDatabase("QSQLITE", "ptcg_conexao"))
{}

GerenciadorBancoDados::~GerenciadorBancoDados()
{
    if (m_banco.isOpen()) m_banco.close();
}

bool GerenciadorBancoDados::inicializar()
{
    const QString caminho = caminhoArquivoBanco();
    QDir().mkpath(QFileInfo(caminho).absolutePath());

    m_banco.setDatabaseName(caminho);
    if (!m_banco.open()) {
        qCritical() << "GerenciadorBancoDados: falha ao abrir banco:"
                    << m_banco.lastError().text();
        return false;
    }

    // Ativa WAL para melhor performance de leitura concorrente
    QSqlQuery(m_banco).exec("PRAGMA journal_mode=WAL");
    QSqlQuery(m_banco).exec("PRAGMA foreign_keys=ON");

    return criarSchema();
}

QSqlDatabase& GerenciadorBancoDados::banco()
{
    return m_banco;
}

QString GerenciadorBancoDados::caminhoArquivoBanco() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + "/ptcgviewer.db";
}

bool GerenciadorBancoDados::criarSchema()
{
    QSqlQuery q(m_banco);

    // Tabela de chaves API (gerenciada por GerenciadorChaves)
    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS chaves_api ("
        "  id_servico TEXT PRIMARY KEY,"
        "  dados_cifrados BLOB NOT NULL"
        ")"
    )) {
        qWarning() << "Schema chaves_api:" << q.lastError().text();
        return false;
    }

    // Cache de metadados de cartas
    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS cache_cartas ("
        "  id          TEXT PRIMARY KEY,"
        "  json_dados  TEXT NOT NULL,"
        "  fonte_api   TEXT NOT NULL,"
        "  atualizado_em INTEGER NOT NULL" // Unix timestamp
        ")"
    )) {
        qWarning() << "Schema cache_cartas:" << q.lastError().text();
        return false;
    }

    // Cache de imagens (BLOB)
    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS cache_imagens ("
        "  url         TEXT PRIMARY KEY,"
        "  dados       BLOB NOT NULL,"
        "  atualizado_em INTEGER NOT NULL"
        ")"
    )) {
        qWarning() << "Schema cache_imagens:" << q.lastError().text();
        return false;
    }

    // Cache de resultados de torneios por carta
    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS cache_resultados ("
        "  nome_carta  TEXT NOT NULL,"
        "  json_dados  TEXT NOT NULL,"
        "  atualizado_em INTEGER NOT NULL,"
        "  PRIMARY KEY (nome_carta)"
        ")"
    )) {
        qWarning() << "Schema cache_resultados:" << q.lastError().text();
        return false;
    }

    return true;
}

} // namespace infraestrutura
