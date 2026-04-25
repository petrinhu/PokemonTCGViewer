#pragma once

#include "dominio/entidades/deck.h"

#include <QString>
#include <QVector>
#include <optional>

namespace dominio {

class IRepositorioDecks {
public:
    virtual ~IRepositorioDecks() = default;

    virtual void                    migrar() = 0;
    virtual void                    criar(const Deck& deck) = 0;
    virtual void                    atualizar(const Deck& deck) = 0;
    virtual void                    deletar(const QString& deck_id) = 0;
    virtual std::optional<Deck>     buscar(const QString& deck_id) const = 0;
    virtual QVector<Deck>           listar() const = 0;
};

} // namespace dominio
