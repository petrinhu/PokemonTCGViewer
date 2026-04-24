#pragma once

#include "dominio/entidades/carta_pokemon.h"

#include <QString>
#include <QByteArray>
#include <optional>

namespace dominio {

class IGerenciadorCache {
public:
    virtual ~IGerenciadorCache() = default;

    virtual bool salvarCarta(const CartaPokemon& carta) = 0;
    virtual std::optional<CartaPokemon> recuperarCarta(const QString& id) const = 0;
    virtual bool salvarImagem(const QString& url, const QByteArray& dados) = 0;
    virtual std::optional<QByteArray> recuperarImagem(const QString& url) const = 0;
};

} // namespace dominio
