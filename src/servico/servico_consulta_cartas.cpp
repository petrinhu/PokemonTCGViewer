#include "servico_consulta_cartas.h"

namespace servico {

ServicoConsultaCartas::ServicoConsultaCartas(
    std::shared_ptr<dominio::IRepositorioCartas> repositorio)
    : m_repositorio(std::move(repositorio))
{}

void ServicoConsultaCartas::consultarCartas(
    const QString& consulta,
    int pagina,
    int tamanho_pagina,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    m_repositorio->buscarCartas(consulta, pagina, tamanho_pagina, callback);
}

void ServicoConsultaCartas::consultarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    m_repositorio->buscarCartaPorId(id, callback);
}

} // namespace servico
