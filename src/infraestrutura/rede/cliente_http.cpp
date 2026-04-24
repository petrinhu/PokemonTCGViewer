#include "cliente_http.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDebug>

namespace infraestrutura {

ClienteHttp::ClienteHttp(QObject* parent)
    : QObject(parent)
{
    // Segue redirects 3xx automaticamente, sem rebaixar segurança (ex: HTTPS→HTTP é bloqueado)
    m_gerenciador.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
}

void ClienteHttp::get(
    const QString& url,
    const QMap<QString, QString>& cabecalhos,
    std::function<void(QByteArray, QString)> callback)
{
    QUrl qurl(url);
    QNetworkRequest requisicao(qurl);

    requisicao.setHeader(QNetworkRequest::UserAgentHeader,
        "PokemonTCGViewer/1.0 (Qt6; Linux)");
    requisicao.setTransferTimeout(10'000);

    for (auto it = cabecalhos.cbegin(); it != cabecalhos.cend(); ++it) {
        requisicao.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }

    qDebug() << "ClienteHttp: GET" << url;

    QNetworkReply* reply = m_gerenciador.get(requisicao);

    connect(reply, &QNetworkReply::finished, reply, [reply, callback, url]() {
        const int status = reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray dados = reply->readAll();
            qDebug() << "ClienteHttp: resposta" << status
                     << url << "—" << dados.size() << "bytes";
            callback(dados, {});
        } else {
            // Inclui o status HTTP no erro para que repositórios possam
            // distinguir "não encontrado" (401/404) de falha real de rede.
            const QString erro = status > 0
                ? QString("HTTP %1: %2").arg(status).arg(reply->errorString())
                : reply->errorString();
            qWarning() << "ClienteHttp: erro" << status << url << "—" << erro;
            callback({}, erro);
        }
        reply->deleteLater();
    });
}

} // namespace infraestrutura
