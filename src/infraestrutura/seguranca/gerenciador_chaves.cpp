#include "gerenciador_chaves.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QSysInfo>

#include <openssl/evp.h>
#include <openssl/rand.h>

#include <cstring>

namespace infraestrutura {

static constexpr int TAMANHO_CHAVE            = 32;     // AES-256
static constexpr int TAMANHO_IV_GCM           = 12;     // recomendado p/ GCM
static constexpr int TAMANHO_TAG              = 16;     // tag de autenticação GCM
static constexpr int TAMANHO_SALT_INSTALACAO  = 16;
static constexpr int PBKDF2_ITERACOES         = 600000; // OWASP 2023 (PBKDF2-HMAC-SHA256)

GerenciadorChaves::GerenciadorChaves(QSqlDatabase& banco)
    : m_banco(banco)
{}

bool GerenciadorChaves::inicializar()
{
    QSqlQuery query(m_banco);
    const QString ddl_chaves = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS chaves_api ("
        "  id_servico TEXT PRIMARY KEY,"
        "  dados_cifrados BLOB NOT NULL"
        ")");
    bool ok = query.exec(ddl_chaves);
    if (!ok)
        qWarning() << "GerenciadorChaves: erro ao criar tabela chaves_api:"
                   << query.lastError().text();

    QSqlQuery q_meta(m_banco);
    const QString ddl_meta = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS kdf_meta ("
        "  id INTEGER PRIMARY KEY,"
        "  salt BLOB NOT NULL"
        ")");
    if (!q_meta.exec(ddl_meta)) {
        qWarning() << "GerenciadorChaves: erro ao criar tabela kdf_meta:"
                   << q_meta.lastError().text();
        ok = false;
    }

    // Gera o salt de instalação uma única vez (aleatório, persistido).
    if (saltInstalacao().isEmpty()) {
        unsigned char salt[TAMANHO_SALT_INSTALACAO];
        if (RAND_bytes(salt, TAMANHO_SALT_INSTALACAO) != 1) {
            qWarning() << "GerenciadorChaves: RAND_bytes falhou ao gerar salt de instalação";
            return false;
        }
        QSqlQuery q_ins(m_banco);
        const QString ins = QStringLiteral(
            "INSERT OR REPLACE INTO kdf_meta (id, salt) VALUES (1, :salt)");
        q_ins.prepare(ins);
        q_ins.bindValue(QStringLiteral(":salt"),
                        QByteArray(reinterpret_cast<char*>(salt), TAMANHO_SALT_INSTALACAO));
        if (!q_ins.exec()) {
            qWarning() << "GerenciadorChaves: erro ao persistir salt de instalação:"
                       << q_ins.lastError().text();
            ok = false;
        }
    }
    return ok;
}

bool GerenciadorChaves::salvarChave(const QString& id_servico, const QString& chave_api)
{
    const QByteArray cifrado = criptografar(chave_api.toUtf8());
    if (cifrado.isEmpty()) return false;

    QSqlQuery query(m_banco);
    const QString stmt = QStringLiteral(
        "INSERT OR REPLACE INTO chaves_api (id_servico, dados_cifrados) "
        "VALUES (:servico, :dados)");
    query.prepare(stmt);
    query.bindValue(QStringLiteral(":servico"), id_servico);
    query.bindValue(QStringLiteral(":dados"),   cifrado);

    if (!query.exec()) {
        qWarning() << "GerenciadorChaves: erro ao salvar chave:" << query.lastError().text();
        return false;
    }
    return true;
}

QString GerenciadorChaves::recuperarChave(const QString& id_servico) const
{
    QSqlQuery query(m_banco);
    const QString stmt = QStringLiteral(
        "SELECT dados_cifrados FROM chaves_api WHERE id_servico = :servico");
    query.prepare(stmt);
    query.bindValue(QStringLiteral(":servico"), id_servico);

    if (!query.exec() || !query.next()) return {};

    const QByteArray cifrado = query.value(0).toByteArray();
    const QByteArray plano   = descriptografar(cifrado);
    if (plano.isEmpty()) return {};
    return QString::fromUtf8(plano);
}

bool GerenciadorChaves::removerChave(const QString& id_servico)
{
    QSqlQuery query(m_banco);
    const QString stmt = QStringLiteral(
        "DELETE FROM chaves_api WHERE id_servico = :servico");
    query.prepare(stmt);
    query.bindValue(QStringLiteral(":servico"), id_servico);
    return query.exec();
}

QByteArray GerenciadorChaves::saltInstalacao() const
{
    QSqlQuery query(m_banco);
    const QString stmt = QStringLiteral("SELECT salt FROM kdf_meta WHERE id = 1");
    if (query.exec(stmt) && query.next())
        return query.value(0).toByteArray();
    return {};
}

QByteArray GerenciadorChaves::derivarChaveMestre() const
{
    if (m_chave_mestre_cache.size() == TAMANHO_CHAVE)
        return m_chave_mestre_cache;

    // Segredo machine-specific (não armazenado) + salt aleatório por instalação.
    const QByteArray semente = (QSysInfo::machineUniqueId()
                              + QSysInfo::productType()).toUtf8();
    const QByteArray salt = saltInstalacao();
    if (salt.isEmpty()) return {};

    QByteArray chave(TAMANHO_CHAVE, '\0');
    if (PKCS5_PBKDF2_HMAC(
            semente.constData(), semente.size(),
            reinterpret_cast<const unsigned char*>(salt.constData()), salt.size(),
            PBKDF2_ITERACOES, EVP_sha256(),
            TAMANHO_CHAVE, reinterpret_cast<unsigned char*>(chave.data())) != 1) {
        qWarning() << "GerenciadorChaves: PBKDF2 falhou na derivação da chave mestre";
        return {};
    }
    m_chave_mestre_cache = chave;
    return chave;
}

QByteArray GerenciadorChaves::criptografar(const QByteArray& dados) const
{
    const QByteArray chave = derivarChaveMestre();
    if (chave.size() != TAMANHO_CHAVE) return {};

    unsigned char iv[TAMANHO_IV_GCM];
    if (RAND_bytes(iv, TAMANHO_IV_GCM) != 1) return {};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    QByteArray ct(dados.size() + EVP_MAX_BLOCK_LENGTH, '\0');
    unsigned char tag[TAMANHO_TAG];
    int len1 = 0, len2 = 0;

    const bool ok =
        EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, TAMANHO_IV_GCM, nullptr) == 1 &&
        EVP_EncryptInit_ex(ctx, nullptr, nullptr,
            reinterpret_cast<const unsigned char*>(chave.constData()), iv) == 1 &&
        EVP_EncryptUpdate(ctx,
            reinterpret_cast<unsigned char*>(ct.data()), &len1,
            reinterpret_cast<const unsigned char*>(dados.constData()), dados.size()) == 1 &&
        EVP_EncryptFinal_ex(ctx,
            reinterpret_cast<unsigned char*>(ct.data()) + len1, &len2) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, TAMANHO_TAG, tag) == 1;

    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return {};
    ct.resize(len1 + len2);

    // Formato armazenado: IV(12) + TAG(16) + ciphertext
    QByteArray resultado;
    resultado.append(reinterpret_cast<char*>(iv),  TAMANHO_IV_GCM);
    resultado.append(reinterpret_cast<char*>(tag), TAMANHO_TAG);
    resultado.append(ct);
    return resultado;
}

QByteArray GerenciadorChaves::descriptografar(const QByteArray& dados_cifrados) const
{
    if (dados_cifrados.size() < TAMANHO_IV_GCM + TAMANHO_TAG) return {};

    const QByteArray chave = derivarChaveMestre();
    if (chave.size() != TAMANHO_CHAVE) return {};

    const auto* p = reinterpret_cast<const unsigned char*>(dados_cifrados.constData());
    const unsigned char* iv = p;
    unsigned char tag[TAMANHO_TAG];
    std::memcpy(tag, p + TAMANHO_IV_GCM, TAMANHO_TAG);

    const int offset = TAMANHO_IV_GCM + TAMANHO_TAG;
    const int tam_ct = dados_cifrados.size() - offset;

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    QByteArray saida(tam_ct + EVP_MAX_BLOCK_LENGTH, '\0');
    int len1 = 0, len2 = 0;

    const bool ok =
        EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, TAMANHO_IV_GCM, nullptr) == 1 &&
        EVP_DecryptInit_ex(ctx, nullptr, nullptr,
            reinterpret_cast<const unsigned char*>(chave.constData()), iv) == 1 &&
        EVP_DecryptUpdate(ctx,
            reinterpret_cast<unsigned char*>(saida.data()), &len1,
            p + offset, tam_ct) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, TAMANHO_TAG, tag) == 1 &&
        // EVP_DecryptFinal_ex só retorna 1 se o tag GCM confere (autenticação).
        EVP_DecryptFinal_ex(ctx,
            reinterpret_cast<unsigned char*>(saida.data()) + len1, &len2) == 1;

    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return {};   // tag inválido => adulterado/chave errada => falha
    saida.resize(len1 + len2);
    return saida;
}

} // namespace infraestrutura
