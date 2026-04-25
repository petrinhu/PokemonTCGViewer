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

    // Cancela todas as requisições GET em vôo. Cada callback ainda pendente
    // será invocado com erro não vazio. Idempotente quando não há pendentes.
    virtual void cancelarPendentes() = 0;
};

} // namespace dominio
