#pragma once

#include "dominio/interfaces/i_repositorio_resultados.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"
#include "infraestrutura/seguranca/gerenciador_chaves.h"

#include <QObject>

namespace infraestrutura {

// API base: https://play.limitlesstcg.com/api
// Sem chave: funciona com rate limit padrão.
// Com chave: rate limit elevado + endpoint /decks.
class RepositorioResultadosLimitless : public QObject, public dominio::IRepositorioResultados {
    Q_OBJECT
public:
    explicit RepositorioResultadosLimitless(
        ClienteHttp& cliente,
        GerenciadorCacheCartas& cache,
        GerenciadorChaves& chaves,
        QObject* parent = nullptr
    );

    void buscarResultadosPorCarta(
        const QString& nome_carta,
        int limite,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    ) override;

    void baixarDeck(
        const QString& deck_id,
        std::function<void(dominio::Deck, QString)> callback
    ) override;

    // Exposto como estático para testes unitários: parse puro JSON->entidade,
    // sem rede (AUD-QA-2). standing = um "standing" da API; torneio = metadados.
    static dominio::ResultadoCompetitivo parsearResultado(
        const QJsonObject& standing,
        const QJsonObject& torneio);

private:
    ClienteHttp&            m_cliente;
    GerenciadorCacheCartas& m_cache;
    GerenciadorChaves&      m_chaves;

    static const QString URL_BASE;

    QMap<QString, QString> cabecalhosAutenticados() const;
    void buscarTorneiosRecentes(
        std::function<void(QJsonArray, QString)> callback
    );
    void filtrarResultadosPorCarta(
        const QJsonArray& torneios,
        const QString&    nome_carta,
        int               limite,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    );
};

} // namespace infraestrutura
