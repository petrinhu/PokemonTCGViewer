#pragma once

#include "dominio/interfaces/i_servico_deckbuilder.h"

namespace servico {

class ServicoDeckbuilder : public dominio::IServicoDeckbuilder {
public:
    dominio::ResultadoAdicao tentarAdicionar(dominio::Deck& deck,
                                              const dominio::CartaPokemon& carta) override;
    void                     remover(dominio::Deck& deck,
                                      const QString& carta_id_api) override;
    void                     removerEmLote(dominio::Deck& deck,
                                            const QStringList& carta_ids_api) override;
    dominio::EstadoValidacao validar(const dominio::Deck& deck) const override;
};

} // namespace servico
