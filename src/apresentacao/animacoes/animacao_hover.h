#pragma once

#include <QObject>

class QWidget;
class QGraphicsOpacityEffect;
class QPropertyAnimation;

namespace apresentacao::animacoes {

// F32.1: dim sutil em widgets opt-in. Opacidade descansa em 0.85 e sobe
// para 1.0 ao receber QEvent::Enter; volta a 0.85 no Leave.
// Não substitui :hover do QSS — atua em paralelo, preservando ícone/cor.
class HoverAnimator : public QObject {
    Q_OBJECT
public:
    explicit HoverAnimator(QWidget* alvo);

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;

private:
    void animarPara(qreal alvo);

    QWidget*                m_alvo{nullptr};
    QGraphicsOpacityEffect* m_efeito{nullptr};
    QPropertyAnimation*     m_anim{nullptr};
};

// Aplica HoverAnimator ao widget. Idempotente: chamadas repetidas no mesmo
// widget são no-op. Marca `setProperty("hover_anim", true)` para depuração.
void aplicarHoverAnim(QWidget* widget);

}  // namespace apresentacao::animacoes
