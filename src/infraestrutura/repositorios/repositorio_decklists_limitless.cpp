#include "repositorio_decklists_limitless.h"

#include <QRegularExpression>
#include <QUrl>
#include <QDateTime>
#include <QPointer>
#include <QDebug>

namespace infraestrutura {

const QString RepositorioDecklistsLimitless::URL_BASE = "https://limitlesstcg.com";

/*static*/ QMap<QString, QString> RepositorioDecklistsLimitless::cabecalhos()
{
    return {
        {"User-Agent",      "PokemonTCGViewer/1.0 (Qt6; Linux)"},
        {"Accept",          "text/html,application/xhtml+xml"},
        {"Accept-Language", "en-US,en;q=0.9"},
    };
}

RepositorioDecklistsLimitless::RepositorioDecklistsLimitless(
    dominio::IClienteHttp&      cliente,
    dominio::IGerenciadorCache& cache,
    QObject* parent)
    : QObject(parent), m_cliente(cliente), m_cache(cache)
{}

void RepositorioDecklistsLimitless::buscarResultadosPorCarta(
    const QString& nome_carta,
    int            limite,
    std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback)
{
    // Formato "SET/NUMERO" (ex: "TWM/130") → URL direta, sem scraping de busca
    if (nome_carta.contains('/')) {
        qDebug() << "RepositorioDecklistsLimitless: caminho direto" << nome_carta;
        buscarDecklists("/cards/" + nome_carta, limite, callback);
        return;
    }

    // Fallback: busca por nome via scraping (pode falhar em sites CSR)
    buscarLinkDaCarta(nome_carta,
        [this, limite, callback](QString caminho, QString erro)
    {
        if (!erro.isEmpty()) { callback({}, erro); return; }
        if (caminho.isEmpty()) {
            callback({}, "Carta não encontrada no Limitless TCG.");
            return;
        }
        buscarDecklists(caminho, limite, callback);
    });
}

void RepositorioDecklistsLimitless::buscarLinkDaCarta(
    const QString& nome_carta,
    std::function<void(QString, QString)> callback)
{
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(nome_carta));
    const QString url     = URL_BASE + "/cards/?q=" + encoded;

    if (auto dados = m_cache.recuperarImagem(url); dados.has_value()) {
        qDebug() << "RepositorioDecklistsLimitless: cache hit busca" << nome_carta;
        callback(extrairPrimeiroCaminhoCarta(*dados), {});
        return;
    }

    qDebug() << "RepositorioDecklistsLimitless: GET busca" << url;
    m_cliente.get(url, cabecalhos(),
        [self = QPointer<RepositorioDecklistsLimitless>(this), url, callback]
        (QByteArray dados, QString erro) mutable
    {
        if (!self) return;
        if (!erro.isEmpty()) { callback({}, erro); return; }
        self->m_cache.salvarImagem(url, dados);
        callback(extrairPrimeiroCaminhoCarta(dados), {});
    });
}

void RepositorioDecklistsLimitless::buscarDecklists(
    const QString& caminho_carta,
    int            limite,
    std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback)
{
    const QString url = URL_BASE + caminho_carta + "/decklists";

    if (auto dados = m_cache.recuperarImagem(url); dados.has_value()) {
        qDebug() << "RepositorioDecklistsLimitless: cache hit decklists" << caminho_carta;
        callback(parsearDecklists(*dados, limite), {});
        return;
    }

    qDebug() << "RepositorioDecklistsLimitless: GET decklists" << url;
    m_cliente.get(url, cabecalhos(),
        [self = QPointer<RepositorioDecklistsLimitless>(this), url, limite, callback]
        (QByteArray dados, QString erro) mutable
    {
        if (!self) return;
        if (!erro.isEmpty()) { callback({}, erro); return; }
        self->m_cache.salvarImagem(url, dados);
        callback(parsearDecklists(dados, limite), {});
    });
}

// Retorna o primeiro caminho /cards/SET/ID encontrado no HTML
/*static*/ QString RepositorioDecklistsLimitless::extrairPrimeiroCaminhoCarta(
    const QByteArray& html)
{
    const QString texto = QString::fromUtf8(html);

    static const QRegularExpression re(
        "href=\"(/cards/[A-Za-z0-9-]+/[A-Za-z0-9]+)\"");
    const auto m = re.match(texto);
    if (!m.hasMatch()) {
        qWarning() << "RepositorioDecklistsLimitless: nenhum link /cards/SET/ID encontrado";
        return {};
    }

    const QString caminho = m.captured(1);
    const QStringList partes = caminho.split('/', Qt::SkipEmptyParts);
    return partes.size() == 3 ? caminho : QString();
}

// Remove tags HTML e normaliza espaços
/*static*/ QString RepositorioDecklistsLimitless::removerTags(const QString& fragmento)
{
    static const QRegularExpression reTags(R"(<[^>]+>)");
    return QString(fragmento).remove(reTags).simplified();
}

/*static*/ QVector<dominio::ResultadoCompetitivo>
RepositorioDecklistsLimitless::parsearDecklists(const QByteArray& html, int limite)
{
    QVector<dominio::ResultadoCompetitivo> resultados;
    const QString texto = QString::fromUtf8(html);

    // A página do Limitless é server-rendered e coloca os decklists numa tabela
    // <table class="data-table striped"> com 4 colunas:
    //   td0: ícones dos Pokémon (<img alt="nome_pokemon">)
    //   td1: <a href=".../decks/list/{ID}">Deck Nome by Jogador</a>
    //   td2: <a href="/tournaments/{ID}">Nome Torneio</a>
    //   td3: Colocação textual ("1st", "13th", "461st")
    // Data, país e record não estão disponíveis nesta rota.
    static const QRegularExpression reTabela(
        R"(<table class="data-table striped">(.*?)</table>)",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reTr(
        R"(<tr[^>]*>(.*?)</tr>)",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reTd(
        R"(<td[^>]*>(.*?)</td>)",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reDeckLink(
        R"RE(<a[^>]+href="[^"]*/decks/list/(\d+)"[^>]*>([^<]+)</a>)RE");
    static const QRegularExpression reTournamentLink(
        R"RE(<a[^>]+href="[^"]*/tournaments/(\d+)"[^>]*>([^<]+)</a>)RE");
    static const QRegularExpression reAlt(R"RE(alt="([^"]+)")RE");
    static const QRegularExpression reNum(R"(\d+)");

    const auto tabelaMatch = reTabela.match(texto);
    if (!tabelaMatch.hasMatch()) {
        qWarning() << "RepositorioDecklistsLimitless: tabela .data-table striped não encontrada";
        return resultados;
    }
    const QString tabela = tabelaMatch.captured(1);

    auto trIt = reTr.globalMatch(tabela);
    while (trIt.hasNext() && resultados.size() < limite) {
        const QString tr = trIt.next().captured(1);

        QStringList tds;
        auto tdIt = reTd.globalMatch(tr);
        while (tdIt.hasNext()) tds << tdIt.next().captured(1);
        if (tds.size() < 4) continue; // linha de cabeçalho <th> ou inválida

        dominio::ResultadoCompetitivo r;

        // td0 — ícones do deck (alt das imagens)
        auto altIt = reAlt.globalMatch(tds[0]);
        while (altIt.hasNext()) r.deck_icones << altIt.next().captured(1);

        // td1 — link do deck + "Deck Nome by Jogador"
        const auto deckMatch = reDeckLink.match(tds[1]);
        if (!deckMatch.hasMatch()) continue;
        r.deck_id                = deckMatch.captured(1);
        const QString deckTexto  = QString(deckMatch.captured(2)).simplified();
        const int     byIdx      = deckTexto.lastIndexOf(QStringLiteral(" by "));
        if (byIdx > 0) {
            r.deck_nome    = deckTexto.left(byIdx).trimmed();
            r.nome_jogador = deckTexto.mid(byIdx + 4).trimmed();
        } else {
            r.deck_nome = deckTexto;
        }

        // td2 — link do torneio
        const auto torneioMatch = reTournamentLink.match(tds[2]);
        if (torneioMatch.hasMatch()) {
            r.id_torneio   = torneioMatch.captured(1);
            r.nome_torneio = QString(torneioMatch.captured(2)).simplified();
        } else {
            r.nome_torneio = removerTags(tds[2]);
        }

        // td3 — colocação numérica a partir de texto tipo "13th"/"461st"
        const auto numMatch = reNum.match(removerTags(tds[3]));
        if (numMatch.hasMatch()) r.colocacao = numMatch.captured(0).toInt();

        if (r.colocacao > 0 && !r.nome_torneio.isEmpty())
            resultados.append(r);
    }

    qDebug() << "RepositorioDecklistsLimitless: parseados" << resultados.size()
             << "de" << limite << "solicitados";
    return resultados;
}

} // namespace infraestrutura
