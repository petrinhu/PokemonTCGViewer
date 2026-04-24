#pragma once

#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QString>
#include <QSqlDatabase>

namespace infraestrutura {

// Armazena e recupera chaves de API com criptografia AES-256-CBC via OpenSSL.
// A chave de criptografia é derivada de um segredo local (machine-specific).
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

    QByteArray criptografar(const QByteArray& dados) const;
    QByteArray descriptografar(const QByteArray& dados_cifrados) const;
    QByteArray derivarChaveMestre() const;
};

} // namespace infraestrutura
