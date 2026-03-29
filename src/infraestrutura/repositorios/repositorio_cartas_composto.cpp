#include "repositorio_cartas_composto.h"

#include <QDebug>

namespace infraestrutura {

RepositorioCartasComposto::RepositorioCartasComposto(
    std::unique_ptr<dominio::IRepositorioCartas> primario,
    std::unique_ptr<dominio::IRepositorioCartas> fallback)
    : m_primario(std::move(primario))
    , m_fallback(std::move(fallback))
{}

void RepositorioCartasComposto::buscarCartas(
    const QString& consulta,
    int pagina,
    int tamanho_pagina,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    m_primario->buscarCartas(consulta, pagina, tamanho_pagina,
        [this, consulta, pagina, tamanho_pagina, callback]
        (QVector<dominio::CartaPokemon> cartas, QString erro)
    {
        if (erro.isEmpty() && !cartas.isEmpty()) {
            callback(cartas, {});
            return;
        }
        qWarning() << "RepositorioComposto: TCGdex falhou, tentando Scrydex:" << erro;
        m_fallback->buscarCartas(consulta, pagina, tamanho_pagina, callback);
    });
}

void RepositorioCartasComposto::buscarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    m_primario->buscarCartaPorId(id,
        [this, id, callback](dominio::CartaPokemon carta, QString erro)
    {
        if (erro.isEmpty() && !carta.id.isEmpty()) {
            callback(carta, {});
            return;
        }
        qWarning() << "RepositorioComposto: TCGdex falhou para id" << id << "- tentando Scrydex";
        m_fallback->buscarCartaPorId(id, callback);
    });
}

} // namespace infraestrutura
