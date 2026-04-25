#pragma once

#include "dominio/interfaces/i_repositorio_cartas.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"

#include <QObject>
#include <QHash>
#include <QJsonObject>

namespace infraestrutura {

// URL base: https://api.pokemontcg.io/v2/ (substituiu Scrydex que passou a exigir auth)
class RepositorioCartasScrydex : public QObject, public dominio::IRepositorioCartas {
    Q_OBJECT
public:
    explicit RepositorioCartasScrydex(
        ClienteHttp& cliente,
        GerenciadorCacheCartas& cache,
        QObject* parent = nullptr
    );

    void buscarCartas(
        const QString& consulta,
        int pagina,
        int tamanho_pagina,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> callback
    ) override;

    void buscarCartaPorId(
        const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> callback
    ) override;

    bool disponivel() const override { return m_disponivel; }

    // Exposto como estático para permitir testes unitários sem HTTP.
    static QVector<dominio::CartaPokemon> parsearJson(const QByteArray& dados);

private:
    ClienteHttp&            m_cliente;
    GerenciadorCacheCartas& m_cache;
    bool                    m_disponivel{true};

    // Cache em memória de set.id → ptcgoCode. A pokemontcg.io ocasionalmente
    // omite ptcgoCode no payload do card mas o endpoint /sets/{id} traz o
    // código correto. Evita refetch redundante na mesma sessão.
    QHash<QString, QString>  m_ptcgo_por_set_id;

    static const QString URL_BASE;
    static dominio::CartaPokemon parsearCarta(const QJsonObject& obj);

    // Busca o ptcgoCode em /sets/{set_id}; usa cache em memória.
    void resolverPtcgoCodeDoSet(
        const QString& set_id,
        std::function<void(QString ptcgoCode)> callback
    );
};

} // namespace infraestrutura
