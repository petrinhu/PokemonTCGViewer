#include "importador_limitless_http.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QRegularExpression>
#include <QStringList>
#include <QDebug>
#include <memory>

namespace infraestrutura {

namespace {

const QString URL_BASE = QStringLiteral("https://limitlesstcg.com");

QString supertipoSecao(const QString& rotulo) {
    if (rotulo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (rotulo == QStringLiteral("Trainer"))  return QStringLiteral("Trainer");
    return QStringLiteral("Energy");
}

} // anon

ImportadorLimitlessHttp::ImportadorLimitlessHttp(
    dominio::IClienteHttp&       cliente,
    dominio::IRepositorioCartas& repo_cartas)
    : m_cliente(cliente), m_repo_cartas(repo_cartas) {}

void ImportadorLimitlessHttp::importar(
    const QString& url_ou_id,
    std::function<void(dominio::ResultadoParsePtcgl)> callback)
{
    static const QRegularExpression reUrlOuId(
        QStringLiteral(R"RE(^(?:https?://(?:www\.)?limitlesstcg\.com/decks/list/)?(\d+)\s*$)RE"));
    const auto m = reUrlOuId.match(url_ou_id.trimmed());
    if (!m.hasMatch()) {
        callback(dominio::ErroParsePtcgl{ 1, QStringLiteral("URL ou ID inválido") });
        return;
    }
    const QString id  = m.captured(1);
    const QString url = URL_BASE + QStringLiteral("/decks/list/") + id;

    const QMap<QString, QString> cabecalhos = {
        { QStringLiteral("User-Agent"), QStringLiteral("PokemonTCGViewer/1.0 (Qt6; Linux)") },
        { QStringLiteral("Accept"),     QStringLiteral("text/html,application/xhtml+xml") },
    };

    m_cliente.get(url, cabecalhos,
        [this, callback](QByteArray dados, QString erro) {
            if (!erro.isEmpty()) {
                callback(dominio::ErroParsePtcgl{ 1,
                    QStringLiteral("Falha HTTP: ") + erro });
                return;
            }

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
                    it.quantidade   = cardMatch.captured(3).toInt();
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

            if (deck.itens.isEmpty()) {
                callback(dominio::ErroParsePtcgl{ 1,
                    QStringLiteral("Nenhuma carta encontrada na página") });
                return;
            }

            // Resolver subtipo_basic via API para cartas Energy
            QVector<int> indicesEnergy;
            for (int i = 0; i < deck.itens.size(); ++i)
                if (deck.itens[i].supertipo == QStringLiteral("Energy"))
                    indicesEnergy << i;

            if (indicesEnergy.isEmpty()) {
                callback(deck);
                return;
            }

            auto deckSp    = std::make_shared<dominio::Deck>(std::move(deck));
            auto pendentes = std::make_shared<int>(indicesEnergy.size());
            auto cbSp      = std::make_shared<
                std::function<void(dominio::ResultadoParsePtcgl)>>(callback);

            for (int idx : indicesEnergy) {
                const QString carta_id = deckSp->itens[idx].carta_id_api;
                m_repo_cartas.buscarCartaPorId(carta_id,
                    [deckSp, pendentes, cbSp, idx]
                    (dominio::CartaPokemon c, QString /*erro*/)
                {
                    if (c.subtipos.contains(QStringLiteral("Basic")))
                        deckSp->itens[idx].subtipo_basic = true;
                    if (--(*pendentes) == 0)
                        (*cbSp)(*deckSp);
                });
            }
        });
}

} // namespace infraestrutura
