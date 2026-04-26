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

    // F38: 2ª coluna de checkbox dedicada à seleção em massa (independente
    // dos pivôs Sinergia). Disponível para TODOS os itens, inclusive energia
    // básica (faz sentido deletar a pilha inteira em uma operação).
    QStringList selecao() const { return m_selecao; }
    void setSelecao(const QStringList& ids);
    void simularAlternarSelecao(const QString& carta_id_api, bool marcar);
    void limparSelecao();

signals:
    void cartaSelecionada(const QString& carta_id_api);
    void pivotsAlterados(const QStringList& ids);
    void selecaoAlterada(const QStringList& ids);

private:
    QListWidget*            m_lista{nullptr};
    QStringList             m_pivots;
    QStringList             m_selecao;
    QHash<QString, QCheckBox*> m_checkboxes;
    QHash<QString, QCheckBox*> m_checkboxes_selecao;
    dominio::Deck           m_deck_atual;
    dominio::EstadoValidacao m_validacao_atual;

    static constexpr int LIMITE_PIVOTS = 3;
};

} // namespace apresentacao
