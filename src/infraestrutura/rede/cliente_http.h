#pragma once

#include "dominio/interfaces/i_cliente_http.h"

#include <QObject>
#include <QNetworkAccessManager>
#include <QString>
#include <QByteArray>
#include <functional>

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

private:
    QNetworkAccessManager m_gerenciador;
};

} // namespace infraestrutura
