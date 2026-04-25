#pragma once

#include "dominio/entidades/deck.h"

#include <QString>
#include <variant>

namespace dominio {

struct ErroParsePtcgl {
    int     linha{0};
    QString mensagem;
};

using ResultadoParsePtcgl = std::variant<Deck, ErroParsePtcgl>;

class ISerializadorPtcgl {
public:
    virtual ~ISerializadorPtcgl() = default;

    virtual QString               emitir(const Deck& deck) const = 0;
    virtual ResultadoParsePtcgl   parsear(const QString& texto) const = 0;
};

} // namespace dominio
