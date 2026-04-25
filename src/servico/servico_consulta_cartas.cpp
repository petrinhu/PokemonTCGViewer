#include "servico_consulta_cartas.h"

#include <memory>

namespace servico {

ServicoConsultaCartas::ServicoConsultaCartas(
    std::shared_ptr<dominio::IRepositorioCartas> repositorio)
    : m_repositorio(std::move(repositorio))
{}

void ServicoConsultaCartas::consultarCartas(
    const QString& consulta,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    // Acumulador compartilhado entre os callbacks recursivos.
    auto acumulado = std::make_shared<QVector<dominio::CartaPokemon>>();

    // Função recursiva que busca página `p` e, se vier cheia, dispara `p+1`.
    auto buscarPagina = std::make_shared<
        std::function<void(int)>>();

    *buscarPagina = [this, consulta, callback, acumulado, buscarPagina](int pagina) {
        m_repositorio->buscarCartas(consulta, pagina, TAMANHO_PAGINA,
            [callback, acumulado, buscarPagina, pagina]
            (QVector<dominio::CartaPokemon> cartas, QString erro)
        {
            if (!erro.isEmpty()) {
                callback({}, erro);
                return;
            }
            *acumulado += cartas;
            if (cartas.size() >= TAMANHO_PAGINA) {
                (*buscarPagina)(pagina + 1);
            } else {
                callback(*acumulado, {});
            }
        });
    };

    (*buscarPagina)(1);
}

void ServicoConsultaCartas::consultarCartaPorId(
    const QString& id,
    std::function<void(dominio::CartaPokemon, QString)> callback)
{
    m_repositorio->buscarCartaPorId(id, callback);
}

} // namespace servico
