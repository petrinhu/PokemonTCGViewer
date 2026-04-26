#pragma once

#include "dominio/criterios_busca.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QVector>
#include <QString>
#include <functional>

namespace dominio {

class IServicoConsultaCartas {
public:
    virtual ~IServicoConsultaCartas() = default;

    // Busca todas as cartas que casam a consulta. O serviço é responsável
    // por paginar internamente quando a fonte limita o tamanho de página.
    virtual void consultarCartas(
        const QString& consulta,
        std::function<void(QVector<CartaPokemon>, QString erro)> callback
    ) = 0;

    virtual void consultarCartaPorId(
        const QString& id,
        std::function<void(CartaPokemon, QString erro)> callback
    ) = 0;

    // F34.2 — busca avançada via critérios estruturados.
    // O serviço compõe a query Lucene (server-side) e aplica filtros
    // client-side residuais (HP range, subtipos, tem habilidade) antes
    // de devolver via callback.
    virtual void consultarCartasComCriterios(
        const CriteriosBusca& criterios,
        std::function<void(QVector<CartaPokemon>, QString erro)> callback
    ) = 0;
};

} // namespace dominio
