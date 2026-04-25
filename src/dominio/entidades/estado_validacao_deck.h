#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

struct EstadoValidacao {
    int         total{0};
    QStringList items_acima_limite;       // carta_id_api das cartas violadoras
    QStringList nomes_acima_limite;       // nomes canônicos que excedem (ex.: "Dragapult")
    bool        violou_limite_ace_spec{false}; // F25.3: deck contém ≥2 cartas ACE SPEC
    bool        completo{false};          // total == deck.tamanho_alvo
    bool        valido{false};            // completo && items_acima_limite.isEmpty() && !violou_limite_ace_spec
};

} // namespace dominio
