#include "cliente_http.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QStringList>
#include <QDebug>

namespace infraestrutura {

namespace {

// Allowlist de redirect (AUD-SEC-4): só seguimos 3xx para os domínios
// registráveis conhecidos do app e nunca rebaixamos https→http. Fecha
// SSRF e vazamento de cabeçalho (ex.: X-Access-Key) via redirect para host
// arbitrário servido por endpoint comprometido.
bool redirectPermitido(const QUrl& origem, const QUrl& destino)
{
    if (origem.scheme() == QLatin1String("https")
            && destino.scheme() != QLatin1String("https"))
        return false;  // recusa downgrade de segurança

    static const QStringList dominios = {
        QStringLiteral("pokemontcg.io"),
        QStringLiteral("limitlesstcg.com"),
    };
    const QString host = destino.host();
    for (const QString& d : dominios) {
        if (host == d || host.endsWith(QLatin1Char('.') + d))
            return true;
    }
    return false;
}

} // anon

ClienteHttp::ClienteHttp(QObject* parent)
    : QObject(parent)
{
    // Aprovação manual de cada redirect: seguimos só 3xx para a allowlist de
    // domínios do app (redirectPermitido) e nunca rebaixamos https→http.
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

    // Segue redirects (3xx) apenas para a allowlist de domínios; bloqueia o
    // resto (SSRF) e o downgrade https→http (AUD-SEC-4).
    connect(reply, &QNetworkReply::redirected, reply, [reply, qurl](const QUrl& destino) {
        if (redirectPermitido(qurl, destino)) {
            qDebug() << "ClienteHttp: redirect aprovado para" << destino.toString();
            reply->redirectAllowed();
        } else {
            qWarning() << "ClienteHttp: redirect BLOQUEADO para" << destino.toString()
                       << "— fora da allowlist ou downgrade de esquema";
            reply->abort();
        }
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
