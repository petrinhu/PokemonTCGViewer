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
    if (it.supertipo == QStringLiteral("Trainer")) return QStringLiteral("Trainer");
    if (it.supertipo == QStringLiteral("Energy"))  return QStringLiteral("Energia");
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
    const QString data = QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy"));

    out += QStringLiteral("<html><body>");
    out += QStringLiteral("<h2>DECK &middot; &quot;%1&quot; <span style='float:right;font-size:80%%'>Data: %2</span></h2>")
           .arg(escapaHtml(deck.nome), data);
    out += QStringLiteral("<p>Jogador: <b>%1</b> &nbsp; Formato: <b>%2</b></p>")
           .arg(escapaHtml(deck.jogador), escapaHtml(formato_detectado));
    out += QStringLiteral("<p>Total: %1/%2 &middot; Status: %3</p>")
           .arg(validacao.total).arg(deck.tamanho_alvo)
           .arg(validacao.valido ? QStringLiteral("&#10003; V&aacute;lido")
                                 : QStringLiteral("&#9888; Verificar"));

    static const QStringList kOrdem = {
        QStringLiteral("Pokémon"),
        QStringLiteral("Trainer"),
        QStringLiteral("Energia"),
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
        out += QStringLiteral("<h3>%1 (%2)</h3>"
            "<table border='1' cellspacing='0' cellpadding='4' width='100%'>"
            "<tr><th align='left' width='8%'>Qtd</th>"
                "<th align='left' width='52%'>Nome</th>"
                "<th align='left' width='18%'>Coleção</th>"
                "<th align='left' width='22%'>Número</th></tr>")
               .arg(escapaHtml(nome)).arg(s.total);
        for (const auto& itm : s.itens) {
            const QString nome_html = itm.subtipo_ace_spec
                ? QStringLiteral("%1 <i>(ACE SPEC)</i>").arg(escapaHtml(itm.nome))
                : escapaHtml(itm.nome);
            // Energia básica: oculta coleção e número para enxugar a tabela.
            const bool energia_basica = itm.supertipo == QStringLiteral("Energy")
                                     && itm.subtipo_basic;
            const QString set_html = energia_basica ? QString() : escapaHtml(itm.set_ptcgo);
            const QString num_html = energia_basica ? QString() : escapaHtml(itm.numero);
            out += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                   .arg(itm.quantidade)
                   .arg(nome_html)
                   .arg(set_html)
                   .arg(num_html);
        }
        out += QStringLiteral("</table>");
    }

    out += QStringLiteral("</body></html>");
    return out;
}

} // namespace servico
