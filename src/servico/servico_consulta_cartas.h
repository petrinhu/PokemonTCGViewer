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
        int pagina,
        int tamanho_pagina,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> callback
    ) override;

    void consultarCartaPorId(
        const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> callback
    ) override;

private:
    std::shared_ptr<dominio::IRepositorioCartas> m_repositorio;
};

} // namespace servico
