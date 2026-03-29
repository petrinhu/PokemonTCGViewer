#include "repositorio_cartas_scrydex.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>

namespace infraestrutura {

const QString RepositorioCartasScrydex::URL_BASE = "https://api.scrydex.com/pokemon/v1";

RepositorioCartasScrydex::RepositorioCartasScrydex(
    ClienteHttp& cliente,
    GerenciadorCacheCartas& cache,
    QObject* parent)
    : QObject(parent), m_cliente(cliente), m_cache(cache)
{}

void RepositorioCartasScrydex::buscarCartas(
    const QString& consulta,
    int pagina,
    int tamanho_pagina,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    QUrl url(URL_BASE + "/cards");
    QUrlQuery params;
    params.addQueryItem("page",     QString::number(pagina));
    params.addQueryItem("pageSize", QString::number(tamanho_pagina));

    if (!consulta.isEmpty()) {
        params.addQueryItem("name", consulta);
    }
    url.setQuery(params);

    m_cliente.get(url.toString(), {}, [this, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            // Scrydex retorna HTTP 401 ou 404 quando nenhuma carta é encontrada.
            // Não é falha de autenticação — tratar como lista vazia.
            if (erro.contains("HTTP 401") || erro.contains("HTTP 404")) {
                qDebug() << "RepositorioScrydex: nenhuma carta encontrada (sem resultados)";
                callback({}, {});
                return;
            }
            m_disponivel = false;
            callback({}, erro);
            return;
        }

        const QJsonObject root  = QJsonDocument::fromJson(dados).object();
        const QJsonArray  array = root["data"].toArray();
        QVector<dominio::CartaPokemon> cartas;

        for (const auto& item : array) {
            cartas.append(parsearCarta(item.toObject()));
        }

        callback(cartas, {});
    });
}

void RepositorioCartasScrydex::buscarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    if (auto cached = m_cache.recuperarCarta(id); cached.has_value()) {
        callback(*cached, {});
        return;
    }

    const QString url = URL_BASE + "/cards/" + id;

    m_cliente.get(url, {}, [this, id, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            m_disponivel = false;
            callback({}, erro);
            return;
        }

        const QJsonObject obj = QJsonDocument::fromJson(dados).object();
        dominio::CartaPokemon carta = parsearCarta(obj);
        m_cache.salvarCarta(carta);
        callback(carta, {});
    });
}

dominio::CartaPokemon RepositorioCartasScrydex::parsearCarta(const QJsonObject& obj) const
{
    dominio::CartaPokemon c;
    c.fonte_api       = "scrydex";
    c.id              = obj["id"].toString();
    c.nome            = obj["name"].toString();
    c.hp              = obj["hp"].toString();
    c.artista         = obj["artist"].toString();
    c.supertipo       = obj["supertype"].toString();
    c.raridade        = obj["rarity"].toString();
    c.numero          = obj["number"].toString();
    c.numero_impresso = obj["printed_number"].toString();

    // Imagens
    const QJsonObject images = obj["images"].toObject();
    c.url_imagem_pequena = images["small"].toString();
    c.url_imagem_grande  = images["large"].toString();

    // Coleção
    const QJsonObject set = obj["set"].toObject();
    c.colecao_id    = set["id"].toString();
    c.colecao_nome  = set["name"].toString();
    c.total_colecao = set["total"].toInt();

    // Tipos/subtipos
    for (const auto& v : obj["types"].toArray())
        c.tipos << v.toString();
    for (const auto& v : obj["subtypes"].toArray())
        c.subtipos << v.toString();

    // Habilidades
    for (const auto& hv : obj["abilities"].toArray()) {
        const QJsonObject ho = hv.toObject();
        dominio::Habilidade h;
        h.tipo      = ho["type"].toString();
        h.nome      = ho["name"].toString();
        h.descricao = ho["text"].toString();
        if (!h.nome.isEmpty())
            c.habilidades.append(h);
    }

    // Ataques
    for (const auto& av : obj["attacks"].toArray()) {
        const QJsonObject ao = av.toObject();
        dominio::Ataque a;
        a.nome             = ao["name"].toString();
        a.descricao        = ao["text"].toString();
        a.dano             = ao["damage"].toVariant().toString();
        a.custo_convertido = ao["converted_energy_cost"].toInt();
        for (const auto& cv : ao["cost"].toArray())
            a.custo << cv.toString();
        c.ataques.append(a);
    }

    // Fraquezas
    for (const auto& fv : obj["weaknesses"].toArray()) {
        const QJsonObject fo = fv.toObject();
        dominio::Fraqueza f;
        f.tipo  = fo["type"].toString();
        f.valor = fo["value"].toString();
        c.fraquezas.append(f);
    }

    // Recuo
    for (const auto& rv : obj["retreat_cost"].toArray())
        c.custo_recuo << rv.toString();
    c.custo_recuo_convertido = obj["converted_retreat_cost"].toInt();

    return c;
}

} // namespace infraestrutura
