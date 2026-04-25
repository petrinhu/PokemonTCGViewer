#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QWidget>
#include <QListWidget>
#include <QCheckBox>
#include <QHash>

namespace apresentacao {

class PainelListaDeck : public QWidget {
    Q_OBJECT
public:
    explicit PainelListaDeck(QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck,
                   const dominio::EstadoValidacao& validacao = {});

    void setPivots(const QStringList& ids);
    QStringList pivots() const { return m_pivots; }
    int contagemCheckboxesVisiveis() const;
    bool checkboxHabilitado(const QString& carta_id_api) const;
    void simularAlternarPivot(const QString& carta_id_api, bool marcar);

signals:
    void cartaSelecionada(const QString& carta_id_api);
    void pivotsAlterados(const QStringList& ids);

private:
    QListWidget*            m_lista{nullptr};
    QStringList             m_pivots;
    QHash<QString, QCheckBox*> m_checkboxes;
    dominio::Deck           m_deck_atual;
    dominio::EstadoValidacao m_validacao_atual;

    static constexpr int LIMITE_PIVOTS = 3;
};

} // namespace apresentacao
