#pragma once

#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QString>
#include <QByteArray>
#include <QSqlDatabase>

namespace infraestrutura {

// Armazena e recupera chaves de API com criptografia AES-256-GCM (AEAD) via
// OpenSSL. A chave mestre é derivada por PBKDF2-HMAC-SHA256 (>=600k iterações)
// a partir de um segredo local (machine-specific) + um salt aleatório por
// instalação, persistido em `kdf_meta`. O modo GCM autentica o ciphertext:
// adulteração ou chave errada falham na verificação do tag (não retornam
// plaintext corrompido). Modelo de ameaça: protege contra cópia casual do .db
// para outra máquina; NÃO protege contra atacante local com acesso à máquina.
class GerenciadorChaves : public dominio::IGerenciadorChaves {
public:
    explicit GerenciadorChaves(QSqlDatabase& banco);

    // Salva uma chave de API criptografada. id_servico = "tcgdex", "scrydex", "limitless"
    bool    salvarChave(const QString& id_servico, const QString& chave_api) override;
    QString recuperarChave(const QString& id_servico) const override;
    bool    removerChave(const QString& id_servico) override;
    bool    inicializar() override;

private:
    QSqlDatabase& m_banco;
    mutable QByteArray m_chave_mestre_cache;   // PBKDF2 é caro: deriva uma vez por instância

    QByteArray criptografar(const QByteArray& dados) const;
    QByteArray descriptografar(const QByteArray& dados_cifrados) const;
    QByteArray derivarChaveMestre() const;
    QByteArray saltInstalacao() const;
};

} // namespace infraestrutura
