#include "repositorio_cartas_scrydex.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>
#include <QRegularExpression>

namespace infraestrutura {

// pokemontcg.io substituiu Scrydex (que passou a exigir autenticação em todos os endpoints)
const QString RepositorioCartasScrydex::URL_BASE = "https://api.pokemontcg.io/v2";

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
        // Se a consulta já é uma expressão Lucene (contém `:` operador de campo,
        // ex.: "set.ptcgoCode:PAL number:191"), passa direto sem envolver em
        // wildcard. Caso contrário, é termo livre → busca por substring no nome.
        if (consulta.contains(':')) {
            params.addQueryItem("q", consulta);
        } else {
            static const QRegularExpression reEspacos(R"(\s+)");
            QString termo = consulta;
            termo.replace(reEspacos, "*");
            params.addQueryItem("q", "name:*" + termo + "*");
        }
    }

    url.setQuery(params);

    m_cliente.get(url.toString(), {}, [this, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            // pokemontcg.io retorna 404 para termo sem resultados
            if (erro.contains("HTTP 404")) {
                qDebug() << "RepositorioCartasPokemonTcg: nenhuma carta encontrada";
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
            auto c = parsearCarta(item.toObject());
            // Cache global por `id` (PK da pokemontcg.io). Idempotente — mesma
            // carta vista N vezes ocupa 1 linha. Evita refetch entre decks.
            if (!c.id.isEmpty()) m_cache.salvarCarta(c);
            cartas.append(std::move(c));
        }

        callback(cartas, {});
    });
}

void RepositorioCartasScrydex::buscarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    if (auto cached = m_cache.recuperarCarta(id); cached.has_value()) {
        // Aceita cache apenas se fonte correta, ptcgoCode populado E (se for
        // Trainer) regras populadas — campo `regras` foi adicionado depois,
        // então cache antigo de Trainer pode estar incompleto.
        const bool fonteOk    = cached->fonte_api == "pokemontcg.io";
        const bool ptcgoOk    = !cached->colecao_ptcgo.isEmpty();
        const bool regrasOk   = cached->supertipo != QStringLiteral("Trainer")
                              || !cached->regras.isEmpty();
        if (fonteOk && ptcgoOk && regrasOk) {
            callback(*cached, {});
            return;
        }
        qDebug() << "RepositorioCartasScrydex: rebuscando" << id
                 << "(fonte:" << cached->fonte_api
                 << " ptcgo:" << !cached->colecao_ptcgo.isEmpty()
                 << " regras:" << !cached->regras.isEmpty() << ")";
    }

    const QString url = URL_BASE + "/cards/" + id;

    m_cliente.get(url, {}, [this, id, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) {
            m_disponivel = false;
            callback({}, erro);
            return;
        }

        // pokemontcg.io envolve o card em { "data": {...} }
        const QJsonObject root = QJsonDocument::fromJson(dados).object();
        const QJsonObject obj  = root.contains("data") ? root["data"].toObject() : root;

        dominio::CartaPokemon carta = parsearCarta(obj);

        // Quando o card endpoint omite ptcgoCode (acontece com alguns sets,
        // ex.: Paldea Evolved sv2 → "PAL"), buscar no /sets/{id} antes de
        // entregar a carta. Caso ainda assim venha vazio, segue como está.
        if (carta.colecao_ptcgo.isEmpty() && !carta.colecao_id.isEmpty()) {
            resolverPtcgoCodeDoSet(carta.colecao_id,
                [this, carta, callback](QString codigo) mutable
            {
                if (!codigo.isEmpty()) carta.colecao_ptcgo = codigo;
                m_cache.salvarCarta(carta);
                callback(carta, {});
            });
            return;
        }

        m_cache.salvarCarta(carta);
        callback(carta, {});
    });
}

void RepositorioCartasScrydex::resolverPtcgoCodeDoSet(
    const QString& set_id,
    std::function<void(QString)> callback)
{
    if (auto it = m_ptcgo_por_set_id.constFind(set_id);
        it != m_ptcgo_por_set_id.constEnd()) {
        callback(it.value());
        return;
    }

    const QString url = URL_BASE + "/sets/" + set_id;
    qDebug() << "RepositorioCartasScrydex: buscando ptcgoCode via" << url;

    m_cliente.get(url, {}, [this, set_id, callback](QByteArray dados, QString erro) {
        if (!erro.isEmpty()) { callback({}); return; }

        const QJsonObject root = QJsonDocument::fromJson(dados).object();
        const QJsonObject obj  = root.contains("data") ? root["data"].toObject() : root;
        const QString codigo   = obj["ptcgoCode"].toString();

        m_ptcgo_por_set_id.insert(set_id, codigo);
        callback(codigo);
    });
}

QVector<dominio::CartaPokemon> RepositorioCartasScrydex::parsearJson(const QByteArray& dados)
{
    const QJsonObject root  = QJsonDocument::fromJson(dados).object();
    const QJsonArray  array = root["data"].toArray();
    QVector<dominio::CartaPokemon> cartas;
    cartas.reserve(array.size());
    for (const auto& item : array)
        cartas.append(parsearCarta(item.toObject()));
    return cartas;
}

dominio::CartaPokemon RepositorioCartasScrydex::parsearCarta(const QJsonObject& obj)
{
    dominio::CartaPokemon c;
    c.fonte_api       = "pokemontcg.io";
    c.id              = obj["id"].toString();
    c.nome            = obj["name"].toString();
    c.hp              = obj["hp"].toString();
    c.artista         = obj["artist"].toString();
    c.supertipo       = obj["supertype"].toString();
    c.raridade        = obj["rarity"].toString();
    c.numero          = obj["number"].toString();
    c.numero_impresso = obj["number"].toString();   // pokemontcg.io usa "number" para ambos

    // Imagens
    const QJsonObject images = obj["images"].toObject();
    c.url_imagem_pequena = images["small"].toString();
    c.url_imagem_grande  = images["large"].toString();

    // Coleção
    const QJsonObject set = obj["set"].toObject();
    c.colecao_id    = set["id"].toString();
    c.colecao_nome  = set["name"].toString();
    c.colecao_ptcgo = set["ptcgoCode"].toString();  // ex: "TWM" — igual ao código Limitless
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
        a.dano             = ao["damage"].toString();   // já é string no pokemontcg.io
        a.custo_convertido = ao["convertedEnergyCost"].toInt();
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

    // Resistências
    for (const auto& rv : obj["resistances"].toArray()) {
        const QJsonObject ro = rv.toObject();
        dominio::Resistencia r;
        r.tipo  = ro["type"].toString();
        r.valor = ro["value"].toString();
        c.resistencias.append(r);
    }

    // Recuo (pokemontcg.io usa camelCase)
    for (const auto& rv : obj["retreatCost"].toArray())
        c.custo_recuo << rv.toString();
    c.custo_recuo_convertido = obj["convertedRetreatCost"].toInt();

    // Texto de regras / efeito (Trainer, Pokémon ex/V/GX, etc.)
    for (const auto& rv : obj["rules"].toArray())
        c.regras << rv.toString();

    // Marca de regulamento (ex: "G", "H", "I")
    c.regulation_mark = obj["regulationMark"].toString();

    return c;
}

} // namespace infraestrutura
