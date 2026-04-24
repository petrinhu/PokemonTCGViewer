#pragma once

#include <QString>

namespace dominio {

class IGerenciadorChaves {
public:
    virtual ~IGerenciadorChaves() = default;

    virtual bool    salvarChave(const QString& id_servico, const QString& chave_api) = 0;
    virtual QString recuperarChave(const QString& id_servico) const = 0;
    virtual bool    removerChave(const QString& id_servico) = 0;
    virtual bool    inicializar() = 0;
};

} // namespace dominio
