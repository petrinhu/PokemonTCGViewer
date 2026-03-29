#pragma once

#include "dominio/interfaces/i_repositorio_cartas.h"

#include <memory>

namespace infraestrutura {

// OCP/LSP: orquestra TCGdex → Scrydex sem que as camadas superiores saibam.
class RepositorioCartasComposto : public dominio::IRepositorioCartas {
public:
    explicit RepositorioCartasComposto(
        std::unique_ptr<dominio::IRepositorioCartas> primario,
        std::unique_ptr<dominio::IRepositorioCartas> fallback
    );

    void buscarCartas(
        const QString& consulta,
        int pagina,
        int tamanho_pagina,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> callback
    ) override;

    void buscarCartaPorId(
        const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> callback
    ) override;

    bool disponivel() const override { return true; }

private:
    std::unique_ptr<dominio::IRepositorioCartas> m_primario;
    std::unique_ptr<dominio::IRepositorioCartas> m_fallback;
};

} // namespace infraestrutura
