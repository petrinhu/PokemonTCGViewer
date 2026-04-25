#pragma once

#include "dominio/interfaces/i_repositorio_decks.h"

#include <QSqlDatabase>

namespace infraestrutura {

class RepositorioDecksSqlite : public dominio::IRepositorioDecks {
public:
    explicit RepositorioDecksSqlite(QSqlDatabase db);

    void                          migrar() override;
    void                          criar(const dominio::Deck& deck) override;
    void                          atualizar(const dominio::Deck& deck) override;
    void                          deletar(const QString& deck_id) override;
    std::optional<dominio::Deck>  buscar(const QString& deck_id) const override;
    QVector<dominio::Deck>        listar() const override;

private:
    mutable QSqlDatabase m_db;
};

} // namespace infraestrutura
