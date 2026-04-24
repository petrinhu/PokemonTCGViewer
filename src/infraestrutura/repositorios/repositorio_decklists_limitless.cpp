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

    // Log diagnóstico: primeiros 800 chars para inspecionar estrutura real do HTML
    qDebug() << "RepositorioDecklistsLimitless: HTML busca (800 chars):"
             << texto.left(800);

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

    // Limita a busca ao <tbody> para evitar capturar o <thead>
    static const QRegularExpression reTbody(
        R"(<tbody[^>]*>(.*?)</tbody>)",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reTr(
        R"(<tr[^>]*>(.*?)</tr>)",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reTd(
        R"(<td[^>]*>(.*?)</td>)",
        QRegularExpression::DotMatchesEverythingOption);

    const auto tbodyMatch = reTbody.match(texto);
    const QString tbody   = tbodyMatch.hasMatch() ? tbodyMatch.captured(1) : texto;

    auto trIt = reTr.globalMatch(tbody);
    while (trIt.hasNext() && resultados.size() < limite) {
        const QString tr = trIt.next().captured(1);

        QStringList celulas;
        auto tdIt = reTd.globalMatch(tr);
        while (tdIt.hasNext())
            celulas << removerTags(tdIt.next().captured(1));

        if (celulas.size() < 4) continue;

        // Colunas esperadas (limitlesstcg.com/cards/SET/ID/decklists):
        // 0: Colocação  1: Jogador  2: País(flag)  3: Deck  4: Torneio  5: Data  6: Record
        bool ok;
        const int colocacao = QString(celulas[0])
            .remove(QRegularExpression("[^0-9]")).toInt(&ok);
        if (!ok || colocacao <= 0) continue;

        dominio::ResultadoCompetitivo r;
        r.colocacao    = colocacao;
        r.nome_jogador = celulas.value(1);
        // celulas[2] = país/bandeira (vazio após remoção de tags)
        r.deck_nome    = celulas.value(3);
        r.nome_torneio = celulas.value(4);

        // Data: tenta ISO "YYYY-MM-DD" ou US "M/d/yyyy"
        const QString dataStr = celulas.value(5);
        r.data = QDateTime::fromString(dataStr, Qt::ISODate);
        if (!r.data.isValid())
            r.data = QDateTime::fromString(dataStr, "M/d/yyyy");

        // Record "W-L-T" ou "W-L"
        const QStringList rec = celulas.value(6).split('-');
        if (rec.size() >= 2) {
            r.vitorias = rec[0].toInt();
            r.derrotas = rec[1].toInt();
            r.empates  = rec.size() > 2 ? rec[2].toInt() : 0;
        }

        if (!r.nome_torneio.isEmpty())
            resultados.append(r);
    }

    qDebug() << "RepositorioDecklistsLimitless: parseados" << resultados.size()
             << "de" << limite << "solicitados";
    return resultados;
}

} // namespace infraestrutura
