#include "exportador_pdf_decklist.h"

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>

namespace {

QString escapaHtml(QString s) {
    s.replace('&', QStringLiteral("&amp;"));
    s.replace('<', QStringLiteral("&lt;"));
    s.replace('>', QStringLiteral("&gt;"));
    s.replace('"', QStringLiteral("&quot;"));
    s.replace('\'', QStringLiteral("&#39;"));
    return s;
}

struct Section {
    QString titulo;
    QVector<dominio::DeckItem> itens;
    int total{0};
};

QString classificar(const dominio::DeckItem& it) {
    if (it.supertipo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (it.supertipo == QStringLiteral("Energy"))  return QStringLiteral("Energy");
    if (it.supertipo == QStringLiteral("Trainer")) {
        if (it.subtipo_trainer == QStringLiteral("Supporter")) return QStringLiteral("Supporter");
        if (it.subtipo_trainer == QStringLiteral("Item"))      return QStringLiteral("Item");
        if (it.subtipo_trainer == QStringLiteral("Stadium"))   return QStringLiteral("Stadium");
        if (it.subtipo_trainer == QStringLiteral("Tool"))      return QStringLiteral("Tool");
        return QStringLiteral("Trainer (outro)");
    }
    return QStringLiteral("Outros");
}

} // anon

namespace servico {

QString ExportadorPdfDecklist::gerarHtml(
    const dominio::Deck& deck,
    const dominio::EstadoValidacao& validacao,
    const QString& formato_detectado) const
{
    QString out;
    const QString data_iso = QDateTime::currentDateTime().toString(Qt::ISODate);

    out += QStringLiteral("<html><body>");
    out += QStringLiteral("<h2>DECK &middot; &quot;%1&quot; <span style='float:right;font-size:80%%'>%2</span></h2>")
           .arg(escapaHtml(deck.nome), data_iso);
    out += QStringLiteral("<p>Jogador: <b>%1</b> &nbsp; Formato: <b>%2</b></p>")
           .arg(escapaHtml(deck.jogador), escapaHtml(formato_detectado));
    out += QStringLiteral("<p>Total: %1/%2 &middot; Status: %3</p>")
           .arg(validacao.total).arg(deck.tamanho_alvo)
           .arg(validacao.valido ? QStringLiteral("&#10003; V&aacute;lido")
                                 : QStringLiteral("&#9888; Verificar"));

    static const QStringList kOrdem = {
        QStringLiteral("Pokémon"),
        QStringLiteral("Supporter"),
        QStringLiteral("Item"),
        QStringLiteral("Stadium"),
        QStringLiteral("Tool"),
        QStringLiteral("Trainer (outro)"),
        QStringLiteral("Energy"),
    };

    QHash<QString, Section> grupos;
    for (const auto& it : deck.itens) {
        const QString cls = classificar(it);
        auto& s = grupos[cls];
        s.titulo = cls;
        s.itens.append(it);
        s.total += it.quantidade;
    }

    for (const QString& nome : kOrdem) {
        auto it = grupos.find(nome);
        if (it == grupos.end() || it->itens.isEmpty()) continue;
        Section& s = it.value();
        std::sort(s.itens.begin(), s.itens.end(),
                  [](const dominio::DeckItem& a, const dominio::DeckItem& b) {
                      if (a.quantidade != b.quantidade) return a.quantidade > b.quantidade;
                      return a.nome < b.nome;
                  });
        out += QStringLiteral("<h3>%1 (%2)</h3><table>")
               .arg(escapaHtml(nome)).arg(s.total);
        for (const auto& itm : s.itens) {
            const QString nome_html = itm.subtipo_ace_spec
                ? QStringLiteral("%1 <i>(ACE SPEC)</i>").arg(escapaHtml(itm.nome))
                : escapaHtml(itm.nome);
            out += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3 %4</td></tr>")
                   .arg(itm.quantidade)
                   .arg(nome_html)
                   .arg(escapaHtml(itm.set_ptcgo))
                   .arg(escapaHtml(itm.numero));
        }
        out += QStringLiteral("</table>");
    }

    out += QStringLiteral("</body></html>");
    return out;
}

} // namespace servico
