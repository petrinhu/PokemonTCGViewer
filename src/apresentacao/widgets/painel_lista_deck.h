#pragma once

#include "dominio/entidades/deck.h"

#include <QWidget>
#include <QListWidget>

namespace apresentacao {

class PainelListaDeck : public QWidget {
    Q_OBJECT
public:
    explicit PainelListaDeck(QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck);

signals:
    void cartaSelecionada(const QString& carta_id_api);

private:
    QListWidget* m_lista{nullptr};
};

} // namespace apresentacao
