#include "gerenciador_cache_cartas.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QDebug>

namespace infraestrutura {

GerenciadorCacheCartas::GerenciadorCacheCartas(QSqlDatabase& banco)
    : m_banco(banco)
{}

bool GerenciadorCacheCartas::expirado(qint64 timestamp, qint64 ttl_seg)
{
    const qint64 agora = QDateTime::currentSecsSinceEpoch();
    return (agora - timestamp) > ttl_seg;
}

bool GerenciadorCacheCartas::salvarCarta(const dominio::CartaPokemon& carta)
{
    QSqlQuery q(m_banco);
    q.prepare(
        "INSERT OR REPLACE INTO cache_cartas"
        " (id, json_dados, fonte_api, atualizado_em, colecao_ptcgo, numero)"
        " VALUES (:id, :json, :fonte, :ts, :set, :num)"
    );
    q.bindValue(":id",    carta.id);
    q.bindValue(":json",  cartaParaJson(carta));
    q.bindValue(":fonte", carta.fonte_api);
    q.bindValue(":ts",    QDateTime::currentSecsSinceEpoch());
    q.bindValue(":set",   carta.colecao_ptcgo);
    q.bindValue(":num",   carta.numero);
    return q.exec();
}

std::optional<dominio::CartaPokemon> GerenciadorCacheCartas::recuperarCarta(const QString& id) const
{
    QSqlQuery q(m_banco);
    q.prepare("SELECT json_dados, atualizado_em FROM cache_cartas WHERE id = :id");
    q.bindValue(":id", id);

    if (!q.exec() || !q.next()) return std::nullopt;

    const qint64 ts = q.value(1).toLongLong();
    if (expirado(ts, TTL_METADADOS_SEG)) return std::nullopt;

    return cartaDeJson(q.value(0).toString());
}

std::optional<dominio::CartaPokemon> GerenciadorCacheCartas::recuperarCartaPorSetNum(
    const QString& colecao_ptcgo, const QString& numero) const
{
    QSqlQuery q(m_banco);
    q.prepare("SELECT json_dados, atualizado_em FROM cache_cartas"
              " WHERE colecao_ptcgo = :set AND numero = :num LIMIT 1");
    q.bindValue(":set", colecao_ptcgo);
    q.bindValue(":num", numero);

    if (!q.exec() || !q.next()) return std::nullopt;

    const qint64 ts = q.value(1).toLongLong();
    if (expirado(ts, TTL_METADADOS_SEG)) return std::nullopt;

    return cartaDeJson(q.value(0).toString());
}

bool GerenciadorCacheCartas::salvarImagem(const QString& url, const QByteArray& dados)
{
    QSqlQuery q(m_banco);
    q.prepare(
        "INSERT OR REPLACE INTO cache_imagens (url, dados, atualizado_em)"
        " VALUES (:url, :dados, :ts)"
    );
    q.bindValue(":url",   url);
    q.bindValue(":dados", dados);
    q.bindValue(":ts",    QDateTime::currentSecsSinceEpoch());
    return q.exec();
}

std::optional<QByteArray> GerenciadorCacheCartas::recuperarImagem(const QString& url) const
{
    QSqlQuery q(m_banco);
    q.prepare("SELECT dados, atualizado_em FROM cache_imagens WHERE url = :url");
    q.bindValue(":url", url);

    if (!q.exec() || !q.next()) return std::nullopt;

    const qint64 ts = q.value(1).toLongLong();
    if (expirado(ts, TTL_IMAGENS_SEG)) return std::nullopt;

    const QByteArray dados = q.value(0).toByteArray();
    if (dados.isEmpty()) return std::nullopt;
    return dados;
}

QStringList GerenciadorCacheCartas::listarNomesConhecidos() const
{
    // O nome da carta fica serializado dentro de json_dados (sem coluna
    // dedicada). Usamos json_extract — disponível no SQLite >= 3.38.
    QStringList nomes;
    QSqlQuery q(m_banco);
    q.prepare(
        "SELECT DISTINCT json_extract(json_dados, '$.nome') AS nome "
        "FROM cache_cartas "
        "WHERE nome IS NOT NULL AND nome <> '' "
        "ORDER BY nome ASC"
    );
    const bool ok = q.exec();
    if (!ok) {
        qWarning() << "GerenciadorCacheCartas::listarNomesConhecidos:"
                   << q.lastError().text();
        return {};
    }
    while (q.next()) nomes << q.value(0).toString();
    return nomes;
}

QString GerenciadorCacheCartas::cartaParaJson(const dominio::CartaPokemon& c)
{
    QJsonObject obj;
    obj["id"]              = c.id;
    obj["nome"]            = c.nome;
    obj["numero"]          = c.numero;
    obj["numero_impresso"] = c.numero_impresso;
    obj["total_colecao"]   = c.total_colecao;
    obj["supertipo"]       = c.supertipo;
    obj["subtipos"]        = QJsonArray::fromStringList(c.subtipos);
    obj["tipos"]           = QJsonArray::fromStringList(c.tipos);
    obj["raridade"]        = c.raridade;
    obj["colecao_id"]      = c.colecao_id;
    obj["colecao_nome"]    = c.colecao_nome;
    obj["colecao_ptcgo"]   = c.colecao_ptcgo;
    obj["hp"]              = c.hp;
    obj["artista"]         = c.artista;
    obj["idioma"]          = c.idioma;
    obj["url_imagem_pequena"] = c.url_imagem_pequena;
    obj["url_imagem_grande"]  = c.url_imagem_grande;
    obj["fonte_api"]       = c.fonte_api;
    obj["custo_recuo_convertido"] = c.custo_recuo_convertido;
    obj["custo_recuo"]     = QJsonArray::fromStringList(c.custo_recuo);
    obj["regras"]          = QJsonArray::fromStringList(c.regras);

    QJsonArray ataques;
    for (const auto& a : c.ataques) {
        QJsonObject ao;
        ao["nome"]             = a.nome;
        ao["descricao"]        = a.descricao;
        ao["dano"]             = a.dano;
        ao["custo_convertido"] = a.custo_convertido;
        ao["custo"]            = QJsonArray::fromStringList(a.custo);
        ataques.append(ao);
    }
    obj["ataques"] = ataques;

    QJsonArray fraquezas;
    for (const auto& f : c.fraquezas) {
        QJsonObject fo;
        fo["tipo"]  = f.tipo;
        fo["valor"] = f.valor;
        fraquezas.append(fo);
    }
    obj["fraquezas"] = fraquezas;

    QJsonArray resistencias;
    for (const auto& r : c.resistencias) {
        QJsonObject ro;
        ro["tipo"]  = r.tipo;
        ro["valor"] = r.valor;
        resistencias.append(ro);
    }
    obj["resistencias"] = resistencias;

    QJsonArray habilidades;
    for (const auto& h : c.habilidades) {
        QJsonObject ho;
        ho["tipo"]      = h.tipo;
        ho["nome"]      = h.nome;
        ho["descricao"] = h.descricao;
        habilidades.append(ho);
    }
    obj["habilidades"] = habilidades;

    return QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

dominio::CartaPokemon GerenciadorCacheCartas::cartaDeJson(const QString& json)
{
    const QJsonObject obj = QJsonDocument::fromJson(json.toUtf8()).object();
    dominio::CartaPokemon c;

    c.id              = obj["id"].toString();
    c.nome            = obj["nome"].toString();
    c.numero          = obj["numero"].toString();
    c.numero_impresso = obj["numero_impresso"].toString();
    c.total_colecao   = obj["total_colecao"].toInt();
    c.supertipo       = obj["supertipo"].toString();
    c.raridade        = obj["raridade"].toString();
    c.colecao_id      = obj["colecao_id"].toString();
    c.colecao_nome    = obj["colecao_nome"].toString();
    c.colecao_ptcgo   = obj["colecao_ptcgo"].toString();
    c.hp              = obj["hp"].toString();
    c.artista         = obj["artista"].toString();
    c.idioma          = obj["idioma"].toString();
    c.url_imagem_pequena = obj["url_imagem_pequena"].toString();
    c.url_imagem_grande  = obj["url_imagem_grande"].toString();
    c.fonte_api       = obj["fonte_api"].toString();
    c.custo_recuo_convertido = obj["custo_recuo_convertido"].toInt();

    for (const auto& v : obj["subtipos"].toArray())
        c.subtipos << v.toString();
    for (const auto& v : obj["tipos"].toArray())
        c.tipos << v.toString();
    for (const auto& v : obj["custo_recuo"].toArray())
        c.custo_recuo << v.toString();
    for (const auto& v : obj["regras"].toArray())
        c.regras << v.toString();

    for (const auto& av : obj["ataques"].toArray()) {
        const QJsonObject ao = av.toObject();
        dominio::Ataque a;
        a.nome             = ao["nome"].toString();
        a.descricao        = ao["descricao"].toString();
        a.dano             = ao["dano"].toString();
        a.custo_convertido = ao["custo_convertido"].toInt();
        for (const auto& cv : ao["custo"].toArray())
            a.custo << cv.toString();
        c.ataques.append(a);
    }

    for (const auto& fv : obj["fraquezas"].toArray()) {
        const QJsonObject fo = fv.toObject();
        dominio::Fraqueza f;
        f.tipo  = fo["tipo"].toString();
        f.valor = fo["valor"].toString();
        c.fraquezas.append(f);
    }

    for (const auto& rv : obj["resistencias"].toArray()) {
        const QJsonObject ro = rv.toObject();
        dominio::Resistencia r;
        r.tipo  = ro["tipo"].toString();
        r.valor = ro["valor"].toString();
        c.resistencias.append(r);
    }

    for (const auto& hv : obj["habilidades"].toArray()) {
        const QJsonObject ho = hv.toObject();
        dominio::Habilidade h;
        h.tipo      = ho["tipo"].toString();
        h.nome      = ho["nome"].toString();
        h.descricao = ho["descricao"].toString();
        c.habilidades.append(h);
    }

    return c;
}

} // namespace infraestrutura
