#include "servico_consulta_cartas.h"

#include "dominio/lucene_builder.h"
#include "dominio/filtros_client.h"

#include <QDebug>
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

void ServicoConsultaCartas::consultarCartasComCriterios(
    const dominio::CriteriosBusca& criterios,
    std::function<void(QVector<dominio::CartaPokemon>, QString)> callback)
{
    if (criterios.vazio()) {
        callback({}, QStringLiteral("Nenhum critério selecionado."));
        return;
    }

    const QString query = dominio::lucene_builder::montar(criterios);
    qDebug() << "ServicoConsultaCartas::consultarCartasComCriterios query:" << query;

    auto acumulado    = std::make_shared<QVector<dominio::CartaPokemon>>();
    auto buscarPagina = std::make_shared<std::function<void(int)>>();

    *buscarPagina = [this, query, criterios, callback, acumulado, buscarPagina](int pagina) {
        qDebug() << "ServicoConsultaCartas: buscando página" << pagina
                 << "(acumulado:" << acumulado->size() << "cartas)";
        m_repositorio->buscarCartas(query, pagina, TAMANHO_PAGINA,
            [criterios, callback, acumulado, buscarPagina, pagina]
            (QVector<dominio::CartaPokemon> cartas, QString erro)
        {
            if (!erro.isEmpty()) {
                qWarning() << "ServicoConsultaCartas: erro na página" << pagina
                           << ":" << erro;
                callback({}, erro);
                return;
            }
            qDebug() << "ServicoConsultaCartas: página" << pagina
                     << "retornou" << cartas.size() << "cartas";
            *acumulado += cartas;
            if (cartas.size() >= TAMANHO_PAGINA) {
                (*buscarPagina)(pagina + 1);
            } else {
                const auto filtradas =
                    dominio::filtros_client::aplicar(*acumulado, criterios);
                qDebug() << "ServicoConsultaCartas: total" << acumulado->size()
                         << "antes do filtro client, " << filtradas.size()
                         << "depois";
                callback(filtradas, {});
            }
        });
    };

    (*buscarPagina)(1);
}

} // namespace servico
