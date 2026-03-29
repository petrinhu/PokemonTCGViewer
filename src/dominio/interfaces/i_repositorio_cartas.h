#pragma once

#include "dominio/entidades/carta_pokemon.h"

#include <QVector>
#include <QString>
#include <functional>

namespace dominio {

// ISP: interface enxuta focada apenas em consulta de cartas
class IRepositorioCartas {
public:
    virtual ~IRepositorioCartas() = default;

    // Busca lista de cartas por nome/filtro. Retorna via callback assíncrono.
    virtual void buscarCartas(
        const QString& consulta,
        int            pagina,
        int            tamanho_pagina,
        std::function<void(QVector<CartaPokemon>, QString erro)> callback
    ) = 0;

    // Busca uma carta específica pelo ID da API.
    virtual void buscarCartaPorId(
        const QString& id,
        std::function<void(CartaPokemon, QString erro)> callback
    ) = 0;

    // Retorna true se este repositório está disponível/acessível.
    virtual bool disponivel() const = 0;
};

} // namespace dominio
