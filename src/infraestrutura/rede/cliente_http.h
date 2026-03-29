#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QString>
#include <QByteArray>
#include <functional>

namespace infraestrutura {

class ClienteHttp : public QObject {
    Q_OBJECT
public:
    explicit ClienteHttp(QObject* parent = nullptr);

    // GET assíncrono. callback(dados, erro)
    void get(
        const QString& url,
        const QMap<QString, QString>& cabecalhos,
        std::function<void(QByteArray, QString)> callback
    );

private:
    QNetworkAccessManager m_gerenciador;
};

} // namespace infraestrutura
