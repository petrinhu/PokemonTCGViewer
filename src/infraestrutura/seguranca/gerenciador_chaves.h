#pragma once

#include <QString>
#include <QSqlDatabase>

namespace infraestrutura {

// Armazena e recupera chaves de API com criptografia AES-256-CBC via OpenSSL.
// A chave de criptografia é derivada de um segredo local (machine-specific).
class GerenciadorChaves {
public:
    explicit GerenciadorChaves(QSqlDatabase& banco);

    // Salva uma chave de API criptografada. id_servico = "tcgdex", "scrydex", "limitless"
    bool salvarChave(const QString& id_servico, const QString& chave_api);

    // Recupera e descriptografa a chave. Retorna QString vazio se não existir.
    QString recuperarChave(const QString& id_servico) const;

    // Remove a chave de um serviço.
    bool removerChave(const QString& id_servico);

    // Garante que a tabela de chaves existe no banco.
    bool inicializar();

private:
    QSqlDatabase& m_banco;

    QByteArray criptografar(const QByteArray& dados) const;
    QByteArray descriptografar(const QByteArray& dados_cifrados) const;
    QByteArray derivarChaveMestre() const;
};

} // namespace infraestrutura
