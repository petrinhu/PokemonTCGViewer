#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QDialog>

class QLabel;
class QPushButton;

namespace apresentacao {

// F39: tela de resultado da validação de um deck. Mostra checklist visual
// item-a-item (✓ verde / ✗ vermelho). Botões Exportar e Editar ficam
// habilitados apenas se o deck for válido. Deletar é sempre habilitado
// e exige confirmação.
class DialogoResultadoValidacao : public QDialog {
    Q_OBJECT
public:
    DialogoResultadoValidacao(const dominio::Deck& deck,
                              const dominio::EstadoValidacao& estado,
                              QWidget* parent = nullptr);

signals:
    void exportarSolicitado(const QString& deck_id);
    void editarSolicitado(const QString& deck_id);
    void deletarSolicitado(const QString& deck_id);

private:
    QLabel* criarItem(bool ok, const QString& descricao);
    void confirmarDelete();

    QString m_deck_id;
    QString m_deck_nome;
    bool    m_valido;
    QPushButton* m_btn_exportar{nullptr};
    QPushButton* m_btn_editar{nullptr};
    QPushButton* m_btn_deletar{nullptr};
    QPushButton* m_btn_fechar{nullptr};
};

}  // namespace apresentacao
