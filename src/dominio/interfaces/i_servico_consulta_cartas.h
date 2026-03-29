#pragma once

#include "dominio/entidades/carta_pokemon.h"

#include <QVector>
#include <QString>
#include <functional>

namespace dominio {

class IServicoConsultaCartas {
public:
    virtual ~IServicoConsultaCartas() = default;

    virtual void consultarCartas(
        const QString& consulta,
        int            pagina,
        int            tamanho_pagina,
        std::function<void(QVector<CartaPokemon>, QString erro)> callback
    ) = 0;

    virtual void consultarCartaPorId(
        const QString& id,
        std::function<void(CartaPokemon, QString erro)> callback
    ) = 0;
};

} // namespace dominio
