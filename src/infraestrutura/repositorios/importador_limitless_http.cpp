#include "importador_limitless_http.h"
#include "parsear_decklist_limitless.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QRegularExpression>
#include <QStringList>
#include <QDebug>
#include <memory>

namespace infraestrutura {

namespace {

const QString URL_BASE = QStringLiteral("https://limitlesstcg.com");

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

            dominio::Deck deck = infraestrutura::parsearDecklistLimitless(dados);

            if (deck.itens.isEmpty()) {
                callback(dominio::ErroParsePtcgl{ 1,
                    QStringLiteral("Nenhuma carta encontrada na página") });
                return;
            }

            // Resolver subtipo_basic (Energy), subtipo_ace_spec (Trainer),
            // subtipo_trainer e regulation_mark (F26) via API.
            // F25.3 depende do flag ACE SPEC para impedir 2ª no editor.
            QVector<int> indicesParaResolver;
            for (int i = 0; i < deck.itens.size(); ++i) {
                const auto& sup = deck.itens[i].supertipo;
                if (sup == QStringLiteral("Energy") || sup == QStringLiteral("Trainer")
                    || sup == QStringLiteral("Pokémon"))
                    indicesParaResolver << i;
            }

            if (indicesParaResolver.isEmpty()) {
                callback(deck);
                return;
            }

            auto deckSp    = std::make_shared<dominio::Deck>(std::move(deck));
            auto pendentes = std::make_shared<int>(indicesParaResolver.size());
            auto cbSp      = std::make_shared<
                std::function<void(dominio::ResultadoParsePtcgl)>>(callback);

            for (int idx : indicesParaResolver) {
                const QString carta_id = deckSp->itens[idx].carta_id_api;
                m_repo_cartas.buscarCartaPorId(carta_id,
                    [deckSp, pendentes, cbSp, idx]
                    (dominio::CartaPokemon c, QString /*erro*/)
                {
                    if (c.subtipos.contains(QStringLiteral("Basic")))
                        deckSp->itens[idx].subtipo_basic = true;
                    if (c.subtipos.contains(QStringLiteral("ACE SPEC")))
                        deckSp->itens[idx].subtipo_ace_spec = true;

                    // F26: capturar regulation_mark e subtipo_trainer.
                    deckSp->itens[idx].regulation_mark = c.regulation_mark;

                    if (deckSp->itens[idx].supertipo == QStringLiteral("Trainer")) {
                        for (const QString& sub : c.subtipos) {
                            if (sub == QStringLiteral("Supporter") || sub == QStringLiteral("Item")
                                || sub == QStringLiteral("Stadium")   || sub == QStringLiteral("Tool")
                                || sub == QStringLiteral("Pokémon Tool")) {
                                deckSp->itens[idx].subtipo_trainer =
                                    (sub == QStringLiteral("Pokémon Tool"))
                                    ? QStringLiteral("Tool") : sub;
                                break;
                            }
                        }
                    }

                    if (--(*pendentes) == 0)
                        (*cbSp)(*deckSp);
                });
            }
        });
}

} // namespace infraestrutura
