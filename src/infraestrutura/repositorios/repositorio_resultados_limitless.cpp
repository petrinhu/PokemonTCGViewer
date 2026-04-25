#include "repositorio_resultados_limitless.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QDateTime>
#include <algorithm>
#include <memory>

namespace infraestrutura {

const QString RepositorioResultadosLimitless::URL_BASE = "https://play.limitlesstcg.com/api";

RepositorioResultadosLimitless::RepositorioResultadosLimitless(
    ClienteHttp& cliente,
    GerenciadorCacheCartas& cache,
    GerenciadorChaves& chaves,
    QObject* parent)
    : QObject(parent), m_cliente(cliente), m_cache(cache), m_chaves(chaves)
{}

QMap<QString, QString> RepositorioResultadosLimitless::cabecalhosAutenticados() const
{
    QMap<QString, QString> cabecalhos;
    const QString chave = m_chaves.recuperarChave("limitless");
    if (!chave.isEmpty()) {
        cabecalhos["X-Access-Key"] = chave;
    }
    return cabecalhos;
}

void RepositorioResultadosLimitless::buscarResultadosPorCarta(
    const QString& nome_carta,
    int limite,
    std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback)
{
    buscarTorneiosRecentes(
        [this, nome_carta, limite, callback](QJsonArray torneios, QString erro)
    {
        if (!erro.isEmpty()) {
            callback({}, erro);
            return;
        }
        filtrarResultadosPorCarta(torneios, nome_carta, limite, callback);
    });
}

void RepositorioResultadosLimitless::buscarTorneiosRecentes(
    std::function<void(QJsonArray, QString)> callback)
{
    const QString url = URL_BASE + "/tournaments?game=PTCG&limit=20";

    m_cliente.get(url, cabecalhosAutenticados(),
        [callback](QByteArray dados, QString erro)
    {
        if (!erro.isEmpty()) {
            callback({}, erro);
            return;
        }
        callback(QJsonDocument::fromJson(dados).array(), {});
    });
}

void RepositorioResultadosLimitless::filtrarResultadosPorCarta(
    const QJsonArray& torneios,
    const QString&    nome_carta,
    int               limite,
    std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback)
{
    if (torneios.isEmpty()) { callback({}, {}); return; }

    constexpr int MAX_CONCORRENTES = 4;

    auto resultados = std::make_shared<QVector<dominio::ResultadoCompetitivo>>();
    auto concluido  = std::make_shared<bool>(false);
    auto pendentes  = std::make_shared<int>(torneios.size());
    auto proximo    = std::make_shared<int>(0);
    auto cb         = std::make_shared<std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)>>(
                          std::move(callback));

    auto lista = std::make_shared<QList<QJsonObject>>();
    for (const auto& tv : torneios) lista->append(tv.toObject());

    // Dispatcher: inicia a próxima requisição da fila.
    // Usa weak_ptr para evitar ciclo de referência — os callbacks da rede
    // mantêm o shared_ptr vivo enquanto houver requisições pendentes.
    auto despachar       = std::make_shared<std::function<void()>>();
    std::weak_ptr<std::function<void()>> despachar_fraco = despachar;

    *despachar = [this, lista, resultados, concluido, pendentes, proximo,
                  nome_carta, limite, cb, despachar_fraco]() mutable
    {
        if (*concluido || *proximo >= lista->size()) return;

        const int         idx = (*proximo)++;
        const QJsonObject tor = (*lista)[idx];
        const QString     url = URL_BASE + "/tournaments/" + tor["id"].toString() + "/standings";

        auto despachar_forte = despachar_fraco.lock();
        if (!despachar_forte) return;

        m_cliente.get(url, cabecalhosAutenticados(),
            [resultados, concluido, pendentes, tor, nome_carta, limite, cb, despachar_forte]
            (QByteArray dados, QString) mutable
        {
            if (!*concluido) {
                for (const auto& sv : QJsonDocument::fromJson(dados).array()) {
                    const QJsonObject standing = sv.toObject();
                    if (standing["deck"].toObject()["name"].toString()
                            .contains(nome_carta, Qt::CaseInsensitive)) {
                        resultados->append(parsearResultado(standing, tor));
                        if (resultados->size() >= limite) {
                            *concluido = true;
                            (*cb)(*resultados, {});
                            return;
                        }
                    }
                }
            }

            if (--(*pendentes) == 0 && !*concluido) {
                (*cb)(*resultados, {});
                return;
            }
            (*despachar_forte)();
        });
    };

    const int n0 = std::min(MAX_CONCORRENTES, (int)lista->size());
    for (int i = 0; i < n0; ++i) (*despachar)();
}

/*static*/ dominio::ResultadoCompetitivo RepositorioResultadosLimitless::parsearResultado(
    const QJsonObject& standing,
    const QJsonObject& torneio)
{
    dominio::ResultadoCompetitivo r;
    r.id_torneio   = torneio["id"].toString();
    r.nome_torneio = torneio["name"].toString();
    r.data         = QDateTime::fromString(torneio["date"].toString(), Qt::ISODate);
    r.online       = false; // detalhes via /details se necessário

    r.jogador      = standing["player"].toString();
    r.nome_jogador = standing["name"].toString();
    r.pais         = standing["country"].toString();
    r.colocacao    = standing["placing"].toInt();

    const QJsonObject record = standing["record"].toObject();
    r.vitorias  = record["wins"].toInt();
    r.derrotas  = record["losses"].toInt();
    r.empates   = record["ties"].toInt();
    r.round_desistencia = standing["drop"].isNull() ? -1 : standing["drop"].toInt();

    const QJsonObject deck = standing["deck"].toObject();
    r.deck_id   = deck["id"].toString();
    r.deck_nome = deck["name"].toString();
    for (const auto& iv : deck["icons"].toArray())
        r.deck_icones << iv.toString();

    return r;
}

void RepositorioResultadosLimitless::baixarDeck(
    const QString& /*deck_id*/,
    std::function<void(dominio::Deck, QString)> callback)
{
    callback({}, QStringLiteral("baixarDeck nao implementado"));
}

} // namespace infraestrutura
