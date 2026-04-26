#pragma once

#include <QMenu>

class QGraphicsOpacityEffect;
class QPropertyAnimation;

namespace apresentacao::animacoes {

// F32.1: QMenu com fade-in de 200ms ao abrir. Usado em popups (menu de
// Exportar do Deckbuilder, context menu da AbaDecks). Não substitui menus
// do QMenuBar para preservar responsividade da navegação por teclado.
class MenuAnimavel : public QMenu {
    Q_OBJECT
public:
    explicit MenuAnimavel(QWidget* parent = nullptr);
    explicit MenuAnimavel(const QString& titulo, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* e) override;

private:
    void configurarEfeito();

    QGraphicsOpacityEffect* m_efeito{nullptr};
    QPropertyAnimation*     m_anim{nullptr};
};

}  // namespace apresentacao::animacoes
