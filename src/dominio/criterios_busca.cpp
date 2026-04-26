#include "dominio/criterios_busca.h"

namespace dominio {

bool CriteriosBusca::vazio() const noexcept
{
    return nome.isEmpty()
        && subtipos_pokemon.isEmpty()
        && subtipos_trainer.isEmpty()
        && subtipos_energia.isEmpty()
        && tem_habilidade == FiltroHabilidade::Qualquer;
}

} // namespace dominio
