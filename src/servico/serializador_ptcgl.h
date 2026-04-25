#pragma once

#include "dominio/interfaces/i_serializador_ptcgl.h"

namespace servico {

class SerializadorPtcgl : public dominio::ISerializadorPtcgl {
public:
    QString                       emitir(const dominio::Deck& deck) const override;
    dominio::ResultadoParsePtcgl  parsear(const QString& texto) const override;
};

} // namespace servico
