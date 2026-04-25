#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"

#include <QDialog>
#include <QListWidget>
#include <memory>

namespace apresentacao {

class DialogoEscolherDeck : public QDialog {
    Q_OBJECT
public:
    explicit DialogoEscolherDeck(
        std::shared_ptr<dominio::IRepositorioDecks> repo,
        QWidget* parent = nullptr);

    // Retorna o id do deck escolhido, ou string vazia se cancelado.
    QString deckEscolhido() const { return m_deck_id_escolhido; }

private slots:
    void aoClicarNovoDeck();
    void aoConfirmar();

private:
    void recarregarLista();

    std::shared_ptr<dominio::IRepositorioDecks> m_repo;
    QListWidget*  m_lista{nullptr};
    QString       m_deck_id_escolhido;
};

} // namespace apresentacao
