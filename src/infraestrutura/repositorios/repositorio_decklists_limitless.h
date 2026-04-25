#pragma once

#include "dominio/interfaces/i_repositorio_resultados.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QObject>

namespace infraestrutura {

// Busca decklists via scraping do site público limitlesstcg.com/cards/.
// Não requer chave de API. Estratégia anti-sobrecarga:
//   - No máximo 2 requests por busca (search + decklists da 1ª carta encontrada)
//   - Requests sequenciais: step 2 só começa após step 1 completar
//   - Cache de 7 dias no HTML baixado (TTL de imagem reutilizado)
//   - Sem retries em caso de erro
class RepositorioDecklistsLimitless
    : public QObject, public dominio::IRepositorioResultados {
    Q_OBJECT
public:
    explicit RepositorioDecklistsLimitless(
        dominio::IClienteHttp&      cliente,
        dominio::IGerenciadorCache& cache,
        QObject* parent = nullptr
    );

    void buscarResultadosPorCarta(
        const QString& nome_carta,
        int            limite,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    ) override;

    void baixarDeck(
        const QString& deck_id,
        std::function<void(dominio::Deck, QString)> callback
    ) override;

private:
    dominio::IClienteHttp&      m_cliente;
    dominio::IGerenciadorCache& m_cache;

    static const QString URL_BASE;

    static QMap<QString, QString> cabecalhos();

    void buscarLinkDaCarta(
        const QString& nome_carta,
        std::function<void(QString caminho, QString erro)> callback
    );

    void buscarDecklists(
        const QString& caminho_carta,
        int            limite,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    );

    // Resolve as datas dos torneios referenciados em `resultados` fazendo um
    // GET por id_torneio único em `/tournaments/{id}`. Invoca o callback final
    // apenas quando todos os fetches completarem (ou imediatamente, se todos já
    // estiverem no cache).
    void enriquecerComDatas(
        QVector<dominio::ResultadoCompetitivo> resultados,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    );

    static QString extrairPrimeiroCaminhoCarta(const QByteArray& html);
    static QString removerTags(const QString& fragmento);
    static QString decodificarEntidadesHtml(QString texto);
    static QVector<dominio::ResultadoCompetitivo> parsearDecklists(
        const QByteArray& html, int limite
    );
    static QDateTime extrairDataTorneio(const QByteArray& html);
};

} // namespace infraestrutura
