#include "dominio/criterios_busca.h"

namespace dominio {

bool CriteriosBusca::vazio() const noexcept
{
    // formato == StandardAtual é considerado neutro (default). Filtragem de
    // rotação só dispara quando combinada com outro critério ou quando o
    // usuário escolheu explicitamente Expandido/SemLimites/Personalizado.
    return nome.isEmpty()
        && supertipos.isEmpty()
        && subtipos_pokemon.isEmpty()
        && subtipos_trainer.isEmpty()
        && subtipos_energia.isEmpty()
        && tipos_elementais.isEmpty()
        && formato == FormatoRotacao::StandardAtual
        && marcas_regulacao.isEmpty()
        && hp_valor == 0
        && sets.isEmpty()
        && raridades.isEmpty()
        && tem_habilidade == FiltroHabilidade::Qualquer;
}

} // namespace dominio
