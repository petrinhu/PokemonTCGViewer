#pragma once

#include "dominio/entidades/parametros_sinergia.h"
#include "dominio/entidades/sugestao_sinergia.h"

#include <QString>
#include <QVector>
#include <functional>

namespace dominio {

class IServicoSinergia {
public:
    virtual ~IServicoSinergia() = default;

    virtual void sugerir(
        const ParametrosSinergia& parametros,
        std::function<void(QVector<SugestaoSinergia>, QString erro)> callback
    ) = 0;
};

} // namespace dominio
