#include "dominio/lucene_builder.h"
#include "dominio/criterios_busca.h"

#include <QStringList>
#include <QRegularExpression>

namespace dominio::lucene_builder {

namespace {

QString parteNome(const QString& nome)
{
    if (nome.isEmpty()) return {};
    static const QRegularExpression reEspacos(R"(\s+)");
    QString termo = nome;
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

} // anon

QString montar(const CriteriosBusca& c)
{
    QStringList partes;
    if (auto p = parteNome(c.nome);                        !p.isEmpty()) partes << p;
    if (auto p = parteOR("supertype", c.supertipos);       !p.isEmpty()) partes << p;
    if (auto p = parteOR("types",     c.tipos_elementais); !p.isEmpty()) partes << p;
    return partes.join(" AND ");
}

} // namespace dominio::lucene_builder
