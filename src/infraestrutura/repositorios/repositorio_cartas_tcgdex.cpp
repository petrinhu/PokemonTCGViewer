#include "repositorio_cartas_tcgdex.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QSslSocket>
#include <QDebug>

namespace infraestrutura {

const QString RepositorioCartasTcgdex::URL_BASE = "https://api.tcgdex.net/v2/en";

RepositorioCartasTcgdex::RepositorioCartasTcgdex(
    ClienteHttp& cliente,
    GerenciadorCacheCartas& cache,
    QObject* parent)
    : QObject(parent), m_cliente(cliente), m_cache(cache)
{
    if (!QSslSocket::supportsSsl()) {
        qCritical() << "TCGdex: SSL não suportado. Versão Qt SSL:"
                    << QSslSocket::sslLibraryVersionString();
    } else {
        qDebug() << "TCGdex: SSL OK:" << QSslSocket::sslLibraryVersionString();
    }
}

void RepositorioCartasTcgdex::buscarCartas(
    const QString& consulta,
    int /*pagina*/,
    int tamanho_pagina,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    // TCGdex v2: parâmetro de filtro é "name=", sem colchetes.
    // O servidor não suporta paginação via query params — limitamos no cliente.
    QString urlStr = URL_BASE + "/cards";
    if (!consulta.isEmpty()) {
        QUrlQuery params;
        params.addQueryItem("name", consulta);
        QUrl url(urlStr);
        url.setQuery(params);
        urlStr = url.toString();
    }

    qDebug() << "TCGdex: GET" << urlStr;

    m_cliente.get(urlStr, {}, [this, callback, tamanho_pagina](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            qWarning() << "TCGdex: erro HTTP:" << erro;
            callback({}, erro);
            return;
        }

        qDebug() << "TCGdex: resposta" << dados.size() << "bytes";

        const QJsonDocument doc = QJsonDocument::fromJson(dados);
        if (doc.isNull()) {
            qWarning() << "TCGdex: JSON inválido, primeiros 200 bytes:"
                       << dados.left(200);
            callback({}, "Resposta inválida do servidor");
            return;
        }

        // Resposta é um array JSON puro (não paginado)
        const QJsonArray array = doc.array();
        qDebug() << "TCGdex:" << array.size() << "cartas recebidas (limitando a" << tamanho_pagina << ")";

        QVector<dominio::CartaPokemon> cartas;
        const int limite = qMin(static_cast<int>(array.size()), tamanho_pagina);
        cartas.reserve(limite);

        for (int i = 0; i < limite; ++i) {
            const QJsonObject obj = array[i].toObject();
            dominio::CartaPokemon resumo;
            resumo.id                 = obj["id"].toString();
            resumo.nome               = obj["name"].toString();
            const QString img_base    = obj["image"].toString();
            resumo.url_imagem_pequena = img_base.isEmpty() ? QString{} : img_base + "/low.webp";
            resumo.url_imagem_grande  = img_base.isEmpty() ? QString{} : img_base + "/high.webp";
            resumo.numero_impresso    = obj["localId"].toString();
            resumo.fonte_api          = "tcgdex";
            cartas.append(resumo);
        }

        callback(cartas, {});
    });
}

void RepositorioCartasTcgdex::buscarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    // Tenta cache primeiro
    if (auto cached = m_cache.recuperarCarta(id); cached.has_value()) {
        callback(*cached, {});
        return;
    }

    const QString url = URL_BASE + "/cards/" + id;

    m_cliente.get(url, {}, [this, id, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            callback({}, erro);
            return;
        }

        const QJsonObject obj = QJsonDocument::fromJson(dados).object();
        dominio::CartaPokemon carta = parsearCarta(obj);
        m_cache.salvarCarta(carta);
        callback(carta, {});
    });
}

dominio::CartaPokemon RepositorioCartasTcgdex::parsearCarta(const QJsonObject& obj) const
{
    dominio::CartaPokemon c;
    c.fonte_api       = "tcgdex";
    c.id              = obj["id"].toString();
    c.nome            = obj["name"].toString();
    c.numero          = obj["localId"].toString();
    c.hp              = QString::number(obj["hp"].toInt());
    c.artista         = obj["illustrator"].toString();
    c.supertipo       = obj["category"].toString();

    // Imagem
    const QString img_base = obj["image"].toString();
    c.url_imagem_pequena = img_base + "/low.webp";
    c.url_imagem_grande  = img_base + "/high.webp";

    // Coleção
    const QJsonObject set = obj["set"].toObject();
    c.colecao_id   = set["id"].toString();
    c.colecao_nome = set["name"].toString();
    c.total_colecao = set["cardCount"].toObject()["official"].toInt();

    // numero_impresso: "001/098"
    c.numero_impresso = QString("%1/%2")
        .arg(c.numero.rightJustified(3, '0'))
        .arg(QString::number(c.total_colecao).rightJustified(3, '0'));

    // Tipos
    for (const auto& v : obj["types"].toArray())
        c.tipos << v.toString();

    // Subtipos
    for (const auto& v : obj["stage"].toArray())
        c.subtipos << v.toString();
    if (c.subtipos.isEmpty() && !obj["stage"].toString().isEmpty())
        c.subtipos << obj["stage"].toString();

    // Raridade
    c.raridade = obj["rarity"].toString();

    // Habilidades
    for (const auto& hv : obj["abilities"].toArray()) {
        const QJsonObject ho = hv.toObject();
        dominio::Habilidade h;
        h.tipo      = ho["type"].toString();
        h.nome      = ho["name"].toString();
        h.descricao = ho["effect"].toString();
        if (!h.nome.isEmpty())
            c.habilidades.append(h);
    }

    // Ataques
    for (const auto& av : obj["attacks"].toArray()) {
        const QJsonObject ao = av.toObject();
        dominio::Ataque a;
        a.nome      = ao["name"].toString();
        a.descricao = ao["effect"].toString();
        a.dano      = ao["damage"].toVariant().toString();
        for (const auto& cv : ao["cost"].toArray())
            a.custo << cv.toString();
        a.custo_convertido = a.custo.size();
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
    for (const auto& rv : obj["retreat"].toArray()) {
        c.custo_recuo << rv.toString();
    }
    c.custo_recuo_convertido = c.custo_recuo.size();

    return c;
}

} // namespace infraestrutura
