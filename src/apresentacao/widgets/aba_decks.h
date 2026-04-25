#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <memory>

namespace apresentacao {

class AbaDecks : public QWidget {
    Q_OBJECT
public:
    explicit AbaDecks(
        std::shared_ptr<dominio::IRepositorioDecks> repo,
        std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
        QWidget* parent = nullptr
    );

    void simularNovoDeck();

signals:
    void abrirDeck(const QString& deck_id);

private:
    void recarregar();
    void importarTexto();

    std::shared_ptr<dominio::IRepositorioDecks>   m_repo;
    std::shared_ptr<dominio::ISerializadorPtcgl>  m_serializador;
    QListWidget* m_lista{nullptr};
    QPushButton* m_btn_novo{nullptr};
    QPushButton* m_btn_importar{nullptr};
};

} // namespace apresentacao
