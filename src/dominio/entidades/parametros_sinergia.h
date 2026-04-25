#pragma once

#include "formato_legal.h"

#include <QString>
#include <QStringList>

namespace dominio {

struct ParametrosSinergia {
    QStringList   carta_ids_pivots;       // 1-3 carta_id_api
    FormatoLegal  formato{FormatoLegal::Standard};
    int           amostra_alvo{30};
    double        threshold_min{0.30};
    int           top_n{30};
};

} // namespace dominio
