#include "repositorio_resultados_limitless.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QDateTime>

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
    // Coleta standings de todos os torneios em paralelo
    auto resultados = std::make_shared<QVector<dominio::ResultadoCompetitivo>>();
    auto pendentes  = std::make_shared<int>(torneios.size());
    auto concluido  = std::make_shared<bool>(false);

    if (torneios.isEmpty()) {
        callback({}, {});
        return;
    }

    for (const auto& tv : torneios) {
        const QJsonObject torneio = tv.toObject();
        const QString id_torneio  = torneio["id"].toString();
        const QString url = URL_BASE + "/tournaments/" + id_torneio + "/standings";

        m_cliente.get(url, cabecalhosAutenticados(),
            [this, resultados, pendentes, concluido, torneio, nome_carta, limite, callback]
            (QByteArray dados, QString /*erro*/) mutable
        {
            if (*concluido) return;

            const QJsonArray standings = QJsonDocument::fromJson(dados).array();
            for (const auto& sv : standings) {
                const QJsonObject standing = sv.toObject();
                // Verifica se o decklist contém a carta buscada
                const QJsonObject deck = standing["deck"].toObject();
                const QString deck_nome = deck["name"].toString();

                if (deck_nome.contains(nome_carta, Qt::CaseInsensitive)) {
                    resultados->append(parsearResultado(standing, torneio));
                    if (resultados->size() >= limite) {
                        *concluido = true;
                        callback(*resultados, {});
                        return;
                    }
                }
            }

            (*pendentes)--;
            if (*pendentes == 0 && !*concluido) {
                callback(*resultados, {});
            }
        });
    }
}

dominio::ResultadoCompetitivo RepositorioResultadosLimitless::parsearResultado(
    const QJsonObject& standing,
    const QJsonObject& torneio) const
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

} // namespace infraestrutura
