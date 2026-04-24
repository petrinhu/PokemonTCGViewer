#include "gerenciador_chaves.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QSysInfo>
#include <QCryptographicHash>

#include <openssl/evp.h>
#include <openssl/rand.h>

namespace infraestrutura {

static constexpr int TAMANHO_CHAVE  = 32; // AES-256
static constexpr int TAMANHO_IV     = 16; // AES block size
static constexpr int TAMANHO_SALT   = 16;

GerenciadorChaves::GerenciadorChaves(QSqlDatabase& banco)
    : m_banco(banco)
{}

bool GerenciadorChaves::inicializar()
{
    QSqlQuery query(m_banco);
    const bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS chaves_api ("
        "  id_servico TEXT PRIMARY KEY,"
        "  dados_cifrados BLOB NOT NULL"
        ")"
    );
    if (!ok) {
        qWarning() << "GerenciadorChaves: erro ao criar tabela:" << query.lastError().text();
    }
    return ok;
}

bool GerenciadorChaves::salvarChave(const QString& id_servico, const QString& chave_api)
{
    const QByteArray cifrado = criptografar(chave_api.toUtf8());
    if (cifrado.isEmpty()) return false;

    QSqlQuery query(m_banco);
    query.prepare(
        "INSERT OR REPLACE INTO chaves_api (id_servico, dados_cifrados) VALUES (:servico, :dados)"
    );
    query.bindValue(":servico", id_servico);
    query.bindValue(":dados",   cifrado);

    if (!query.exec()) {
        qWarning() << "GerenciadorChaves: erro ao salvar chave:" << query.lastError().text();
        return false;
    }
    return true;
}

QString GerenciadorChaves::recuperarChave(const QString& id_servico) const
{
    QSqlQuery query(m_banco);
    query.prepare("SELECT dados_cifrados FROM chaves_api WHERE id_servico = :servico");
    query.bindValue(":servico", id_servico);

    if (!query.exec() || !query.next()) return {};

    const QByteArray cifrado = query.value(0).toByteArray();
    const QByteArray plano   = descriptografar(cifrado);
    return QString::fromUtf8(plano);
}

bool GerenciadorChaves::removerChave(const QString& id_servico)
{
    QSqlQuery query(m_banco);
    query.prepare("DELETE FROM chaves_api WHERE id_servico = :servico");
    query.bindValue(":servico", id_servico);
    return query.exec();
}

QByteArray GerenciadorChaves::derivarChaveMestre() const
{
    // Segredo derivado de informações da máquina — sem armazenar a chave em disco
    const QString semente = QSysInfo::machineUniqueId()
                          + QSysInfo::productType()
                          + "ptcgviewer_salt_v1";
    return QCryptographicHash::hash(semente.toUtf8(), QCryptographicHash::Sha256);
}

QByteArray GerenciadorChaves::criptografar(const QByteArray& dados) const
{
    const QByteArray chave_mestre = derivarChaveMestre();

    unsigned char salt[TAMANHO_SALT];
    unsigned char iv[TAMANHO_IV];
    unsigned char chave[TAMANHO_CHAVE];

    if (RAND_bytes(salt, TAMANHO_SALT) != 1) return {};
    if (RAND_bytes(iv, TAMANHO_IV) != 1)     return {};

    // Deriva chave AES a partir da chave mestre + salt
    if (!EVP_BytesToKey(
            EVP_aes_256_cbc(), EVP_sha256(),
            salt,
            reinterpret_cast<const unsigned char*>(chave_mestre.constData()),
            chave_mestre.size(),
            1, chave, nullptr
        )) return {};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    QByteArray saida(dados.size() + EVP_MAX_BLOCK_LENGTH, '\0');
    int len1 = 0, len2 = 0;

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, chave, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    if (EVP_EncryptUpdate(ctx,
            reinterpret_cast<unsigned char*>(saida.data()), &len1,
            reinterpret_cast<const unsigned char*>(dados.constData()), dados.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    if (EVP_EncryptFinal_ex(ctx,
            reinterpret_cast<unsigned char*>(saida.data()) + len1, &len2) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    EVP_CIPHER_CTX_free(ctx);

    saida.resize(len1 + len2);

    // Formato armazenado: SALT(16) + IV(16) + dados_cifrados
    QByteArray resultado;
    resultado.append(reinterpret_cast<char*>(salt), TAMANHO_SALT);
    resultado.append(reinterpret_cast<char*>(iv),   TAMANHO_IV);
    resultado.append(saida);
    return resultado;
}

QByteArray GerenciadorChaves::descriptografar(const QByteArray& dados_cifrados) const
{
    if (dados_cifrados.size() < TAMANHO_SALT + TAMANHO_IV + 1) return {};

    const QByteArray chave_mestre = derivarChaveMestre();

    unsigned char salt[TAMANHO_SALT];
    unsigned char iv[TAMANHO_IV];
    unsigned char chave[TAMANHO_CHAVE];

    memcpy(salt, dados_cifrados.constData(),                    TAMANHO_SALT);
    memcpy(iv,   dados_cifrados.constData() + TAMANHO_SALT,     TAMANHO_IV);

    if (!EVP_BytesToKey(
            EVP_aes_256_cbc(), EVP_sha256(),
            salt,
            reinterpret_cast<const unsigned char*>(chave_mestre.constData()),
            chave_mestre.size(),
            1, chave, nullptr
        )) return {};

    const int offset      = TAMANHO_SALT + TAMANHO_IV;
    const int tamanho_enc = dados_cifrados.size() - offset;

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    QByteArray saida(tamanho_enc + EVP_MAX_BLOCK_LENGTH, '\0');
    int len1 = 0, len2 = 0;

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, chave, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    if (EVP_DecryptUpdate(ctx,
            reinterpret_cast<unsigned char*>(saida.data()), &len1,
            reinterpret_cast<const unsigned char*>(dados_cifrados.constData()) + offset,
            tamanho_enc) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    if (EVP_DecryptFinal_ex(ctx,
            reinterpret_cast<unsigned char*>(saida.data()) + len1, &len2) != 1) {
        EVP_CIPHER_CTX_free(ctx); return {};
    }
    EVP_CIPHER_CTX_free(ctx);

    saida.resize(len1 + len2);
    return saida;
}

} // namespace infraestrutura
