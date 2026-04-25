#pragma once

#include "dominio/interfaces/i_serializador_ptcgl.h"

#include <QString>
#include <functional>

namespace dominio {

class IImportadorLimitless {
public:
    virtual ~IImportadorLimitless() = default;

    // url_ou_id: aceita "https://limitlesstcg.com/decks/list/24769" ou "24769".
    // callback recebe Deck importado ou ErroParsePtcgl com mensagem.
    virtual void importar(
        const QString& url_ou_id,
        std::function<void(ResultadoParsePtcgl)> callback
    ) = 0;
};

} // namespace dominio
