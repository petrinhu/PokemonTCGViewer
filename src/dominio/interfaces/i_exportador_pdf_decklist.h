#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QString>

namespace dominio {

class IExportadorPdfDecklist {
public:
    virtual ~IExportadorPdfDecklist() = default;

    // Gera o corpo HTML do PDF de decklist textual.
    // `formato_detectado` é uma string já calculada por `detectarFormato`
    // (Standard | Expanded | Sem rotação | Indeterminado).
    virtual QString gerarHtml(const Deck& deck,
                              const EstadoValidacao& validacao,
                              const QString& formato_detectado) const = 0;
};

} // namespace dominio
