#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/resultado_competitivo.h"

#include <QVector>
#include <QString>
#include <functional>

namespace dominio {

class IRepositorioResultados {
public:
    virtual ~IRepositorioResultados() = default;

    // Busca resultados de torneios que contêm a carta informada.
    virtual void buscarResultadosPorCarta(
        const QString& nome_carta,
        int            limite,
        std::function<void(QVector<ResultadoCompetitivo>, QString erro)> callback
    ) = 0;

    // Baixa decklist completa de um id Limitless. Erro vazio em sucesso.
    virtual void baixarDeck(
        const QString& deck_id,
        std::function<void(Deck deck, QString erro)> callback
    ) = 0;
};

} // namespace dominio
