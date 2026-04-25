#pragma once

#include <QDialog>

class QTabWidget;

namespace apresentacao {

// F30 (parcial): janela de Ajuda com tutoriais e regras de jogo.
// Não-modal — usuário pode deixar aberta enquanto interage com o app.
// Aberta via tecla F1 ou botão "Ajuda" no header da janela principal.
class DialogoAjuda : public QDialog {
    Q_OBJECT
public:
    explicit DialogoAjuda(QWidget* parent = nullptr);

private:
    QTabWidget* m_abas{nullptr};
};

} // namespace apresentacao
