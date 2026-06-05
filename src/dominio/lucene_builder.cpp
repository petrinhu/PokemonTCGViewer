#include "dominio/lucene_builder.h"
#include "dominio/criterios_busca.h"

#include <QStringList>
#include <QRegularExpression>

namespace dominio::lucene_builder {

namespace {

// Escapa os metacaracteres do Lucene (equivalente a QueryParser.escape) para
// tratá-los como literais — evita query malformada e injeção de campo/operador
// via nomes como "Ho-Oh", "Type: Null" ou termo do usuário contendo ':' '(' '-'.
QString escaparLucene(const QString& texto)
{
    static const QString meta = R"(\+-!():^[]"{}~*?|&/)";
    QString out;
    out.reserve(texto.size() * 2);
    for (const QChar c : texto) {
        if (meta.contains(c)) out.append(QLatin1Char('\\'));
        out.append(c);
    }
    return out;
}

QString parteNome(const QString& nome)
{
    if (nome.isEmpty()) return {};
    static const QRegularExpression reEspacos(R"(\s+)");
    // Escapa primeiro os literais do usuário; só DEPOIS injeta os curingas '*'
    // das lacunas entre palavras (que são intencionais, não devem ser escapados).
    QString termo = escaparLucene(nome);
    termo.replace(reEspacos, "*");
    return QStringLiteral("name:*%1*").arg(termo);
}

QString parteOR(const QString& campo, const QStringList& valores)
{
    if (valores.isEmpty()) return {};
    if (valores.size() == 1)
        return QStringLiteral("%1:%2").arg(campo, valores.first());
    QStringList itens;
    for (const auto& v : valores) itens << QStringLiteral("%1:%2").arg(campo, v);
    return QStringLiteral("(%1)").arg(itens.join(" OR "));
}

QString parteRotacao(const CriteriosBusca& c)
{
    if (c.formato == FormatoRotacao::SemLimites) return {};
    if (c.marcas_regulacao.isEmpty())            return {};
    return parteOR("regulationMark", c.marcas_regulacao);
}

QString parteRaridades(const QStringList& valores)
{
    if (valores.isEmpty()) return {};
    QStringList itens;
    for (const auto& v : valores) {
        if (v.contains(' ')) itens << QStringLiteral("rarity:\"%1\"").arg(v);
        else                  itens << QStringLiteral("rarity:%1").arg(v);
    }
    if (itens.size() == 1) return itens.first();
    return QStringLiteral("(%1)").arg(itens.join(" OR "));
}

} // anon

QString montar(const CriteriosBusca& c)
{
    QStringList partes;
    if (auto p = parteNome(c.nome);                        !p.isEmpty()) partes << p;
    if (auto p = parteOR("supertype", c.supertipos);       !p.isEmpty()) partes << p;
    if (auto p = parteOR("types",     c.tipos_elementais); !p.isEmpty()) partes << p;
    if (auto p = parteOR("set.id",    c.sets);             !p.isEmpty()) partes << p;
    if (auto p = parteRaridades(c.raridades);              !p.isEmpty()) partes << p;
    if (auto p = parteRotacao(c);                          !p.isEmpty()) partes << p;
    return partes.join(" AND ");
}

} // namespace dominio::lucene_builder
