#pragma once

#include "dominio/interfaces/i_cliente_http.h"

#include <QObject>
#include <QNetworkAccessManager>
#include <QString>
#include <QByteArray>
#include <QSet>
#include <functional>

class QNetworkReply;

namespace infraestrutura {

class ClienteHttp : public QObject, public dominio::IClienteHttp {
    Q_OBJECT
public:
    explicit ClienteHttp(QObject* parent = nullptr);

    // GET assíncrono. callback(dados, erro)
    void get(
        const QString& url,
        const QMap<QString, QString>& cabecalhos,
        std::function<void(QByteArray, QString)> callback
    ) override;

    void cancelarPendentes() override;

private:
    QNetworkAccessManager  m_gerenciador;
    QSet<QNetworkReply*>   m_pendentes;
};

} // namespace infraestrutura
