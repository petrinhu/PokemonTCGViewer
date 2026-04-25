#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

struct EstadoValidacao {
    int         total{0};
    QStringList items_acima_limite; // carta_id_api das cartas com >4 e não-básicas
    bool        completo{false};    // total == 60
    bool        valido{false};      // completo && items_acima_limite.isEmpty()
};

} // namespace dominio
