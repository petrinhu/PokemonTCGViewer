#pragma once

#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_repositorio_cartas.h"

#include <memory>

namespace servico {

class ServicoConsultaCartas : public dominio::IServicoConsultaCartas {
public:
    explicit ServicoConsultaCartas(
        std::shared_ptr<dominio::IRepositorioCartas> repositorio
    );

    void consultarCartas(
        const QString& consulta,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> callback
    ) override;

    void consultarCartaPorId(
        const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> callback
    ) override;

    void consultarCartasComCriterios(
        const dominio::CriteriosBusca& criterios,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> callback
    ) override;

    // pageSize máximo aceito pela pokemontcg.io é 250 (limite silencioso).
    static constexpr int TAMANHO_PAGINA = 250;

private:
    std::shared_ptr<dominio::IRepositorioCartas> m_repositorio;
};

} // namespace servico
