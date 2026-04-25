#include "cliente_http.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDebug>

namespace infraestrutura {

ClienteHttp::ClienteHttp(QObject* parent)
    : QObject(parent)
{
    // Aprovação manual de cada redirect — permite cross-origin (ex: limitlesstcg.com → www.)
    // sem depender dos critérios de "segurança" do Qt que bloqueiam redirects legítimos.
    m_gerenciador.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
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
    m_pendentes.insert(reply);

    // Aprova todos os redirects (3xx) sem restrição de origem
    connect(reply, &QNetworkReply::redirected, reply, [reply](const QUrl& destino) {
        qDebug() << "ClienteHttp: redirect aprovado para" << destino.toString();
        reply->redirectAllowed();
    });

    connect(reply, &QNetworkReply::finished, reply, [this, reply, callback, url]() {
        m_pendentes.remove(reply);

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

void ClienteHttp::cancelarPendentes()
{
    // Aborta todos os replies em vôo. Os callbacks `finished` ainda serão
    // invocados (com erro) e cuidarão de remover-se de m_pendentes.
    const auto pendentes = m_pendentes; // cópia para iterar com segurança
    for (QNetworkReply* reply : pendentes) {
        if (reply && reply->isRunning())
            reply->abort();
    }
}

} // namespace infraestrutura
