#pragma once

#include "dominio/interfaces/i_repositorio_cartas.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"

#include <QObject>

namespace infraestrutura {

// URL base: https://api.tcgdex.net/v2/
class RepositorioCartasTcgdex : public QObject, public dominio::IRepositorioCartas {
    Q_OBJECT
public:
    explicit RepositorioCartasTcgdex(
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

    bool disponivel() const override { return true; }

private:
    ClienteHttp&           m_cliente;
    GerenciadorCacheCartas& m_cache;

    static const QString URL_BASE;
    dominio::CartaPokemon parsearCarta(const QJsonObject& obj) const;
};

} // namespace infraestrutura
