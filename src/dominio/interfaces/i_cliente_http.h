#pragma once

#include <QString>
#include <QByteArray>
#include <QMap>
#include <functional>

namespace dominio {

class IClienteHttp {
public:
    virtual ~IClienteHttp() = default;

    virtual void get(
        const QString& url,
        const QMap<QString, QString>& cabecalhos,
        std::function<void(QByteArray, QString)> callback) = 0;
};

} // namespace dominio
