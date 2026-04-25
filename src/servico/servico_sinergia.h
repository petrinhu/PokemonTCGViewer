#pragma once

#include "dominio/interfaces/i_servico_sinergia.h"
#include "dominio/interfaces/i_repositorio_resultados.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"

#include <QHash>
#include <QPair>
#include <QSet>
#include <memory>

namespace servico {

class ServicoSinergia
    : public dominio::IServicoSinergia
    , public std::enable_shared_from_this<ServicoSinergia>
{
public:
    ServicoSinergia(
        std::shared_ptr<dominio::IRepositorioResultados> repo_resultados,
        std::shared_ptr<dominio::IServicoConsultaCartas> servico_consulta
    );

    void sugerir(
        const dominio::ParametrosSinergia& parametros,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString erro)> callback
    ) override;

    static double pesoColocacao(int colocacao);

    static QVector<dominio::SugestaoSinergia> rankear(
        const QVector<QPair<int /*colocacao*/, dominio::Deck>>& amostra,
        const QStringList& carta_ids_pivots,
        const dominio::ParametrosSinergia& parametros,
        const QHash<QString /*set/numero*/, dominio::CartaPokemon>& metadata
    );

private:
    std::shared_ptr<dominio::IRepositorioResultados> m_repo_resultados;
    std::shared_ptr<dominio::IServicoConsultaCartas> m_servico_consulta;

    void buscarAmostrasEAgrega(
        const dominio::ParametrosSinergia& parametros,
        const QHash<QString, QString>& nomes_pivots,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback);

    void baixarEAgrega(
        const dominio::ParametrosSinergia& parametros,
        const QVector<QPair<int, QString>>& deck_ids_ordenados,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback);

    void enriquecerEFinaliza(
        const dominio::ParametrosSinergia& parametros,
        const QVector<QPair<int, dominio::Deck>>& decks,
        const QSet<QString>& chaves_unicas,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback);

    void finaliza(
        const dominio::ParametrosSinergia& parametros,
        const QVector<QPair<int, dominio::Deck>>& decks,
        const QHash<QString, dominio::CartaPokemon>& metadata,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback);
};

} // namespace servico
