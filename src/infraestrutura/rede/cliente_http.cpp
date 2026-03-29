#include "cliente_http.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDebug>

namespace infraestrutura {

ClienteHttp::ClienteHttp(QObject* parent)
    : QObject(parent)
{}

void ClienteHttp::get(
    const QString& url,
    const QMap<QString, QString>& cabecalhos,
    std::function<void(QByteArray, QString)> callback)
{
    QUrl qurl(url);
    QNetworkRequest requisicao(qurl);

    requisicao.setHeader(QNetworkRequest::UserAgentHeader,
        "PokemonTCGViewer/1.0 (Qt6; Linux)");

    for (auto it = cabecalhos.cbegin(); it != cabecalhos.cend(); ++it) {
        requisicao.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }

    qDebug() << "ClienteHttp: GET" << url;

    QNetworkReply* reply = m_gerenciador.get(requisicao);

    connect(reply, &QNetworkReply::finished, [reply, callback, url]() {
        const int status = reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray dados = reply->readAll();
            qDebug() << "ClienteHttp: resposta" << status
                     << url << "—" << dados.size() << "bytes";
            callback(dados, {});
        } else {
            qWarning() << "ClienteHttp: erro" << status
                       << url << "—" << reply->errorString();
            callback({}, reply->errorString());
        }
        reply->deleteLater();
    });
}

} // namespace infraestrutura
