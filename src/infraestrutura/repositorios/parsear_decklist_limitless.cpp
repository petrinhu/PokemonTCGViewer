#include "parsear_decklist_limitless.h"

#include <QRegularExpression>
#include <QString>

namespace infraestrutura {

namespace {

QString supertipoSecao(const QString& rotulo) {
    if (rotulo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (rotulo == QStringLiteral("Trainer"))  return QStringLiteral("Trainer");
    return QStringLiteral("Energy");
}

} // anon

dominio::Deck parsearDecklistLimitless(const QByteArray& dados) {
    const QString html = QString::fromUtf8(dados);
    dominio::Deck deck;

    // Extrair título
    static const QRegularExpression reTitulo(
        QStringLiteral(R"RE(<title>([^<]+?)\s*[–-]\s*Limitless</title>)RE"));
    if (const auto mt = reTitulo.match(html); mt.hasMatch())
        deck.nome = mt.captured(1).trimmed();
    else
        deck.nome = QStringLiteral("Importado do Limitless");

    // Padrões de parse
    static const QRegularExpression reSecao(
        QStringLiteral(R"RE(<h\d[^>]*>\s*(Pokémon|Trainer|Energy)\s*\(\d+\)\s*</h\d>)RE"));
    static const QRegularExpression reCard(
        QStringLiteral(
            R"RE(<div class="decklist-card"[^>]*data-set="([^"]+)"[^>]*data-number="([^"]+)"[^>]*>\s*<a[^>]*>\s*<span class="card-count">(\d+)</span>\s*<span class="card-name">([^<]+)</span>)RE"));

    // Iterar tokens em ordem para rastrear seção atual
    QString secaoAtual = QStringLiteral("Pokémon");
    int pos = 0;
    while (pos < html.size()) {
        const auto secMatch  = reSecao.match(html, pos);
        const auto cardMatch = reCard.match(html, pos);

        const int proxSecao = secMatch.hasMatch()  ? secMatch.capturedStart()  : html.size();
        const int proxCard  = cardMatch.hasMatch() ? cardMatch.capturedStart() : html.size();

        if (proxCard < proxSecao && cardMatch.hasMatch()) {
            dominio::DeckItem it;
            it.set_ptcgo    = cardMatch.captured(1);
            it.numero       = cardMatch.captured(2);
            it.quantidade   = qBound(1, cardMatch.captured(3).toInt(), 60);  // AUD-SEC-7: clamp [1,60]
            it.nome         = cardMatch.captured(4).trimmed();
            it.supertipo    = secaoAtual;
            it.subtipo_basic = false; // resolvido depois para Energy
            it.carta_id_api = it.set_ptcgo.toLower() + QStringLiteral("-") + it.numero;
            deck.itens.append(it);
            pos = cardMatch.capturedEnd();
        } else if (secMatch.hasMatch()) {
            secaoAtual = supertipoSecao(secMatch.captured(1));
            pos = secMatch.capturedEnd();
        } else {
            break;
        }
    }

    return deck;
}

} // namespace infraestrutura
