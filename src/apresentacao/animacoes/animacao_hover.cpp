#include "animacao_hover.h"

#include <QEasingCurve>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QWidget>

namespace apresentacao::animacoes {

namespace {
constexpr int   DURACAO_MS        = 150;
constexpr qreal OPACIDADE_NORMAL  = 0.85;
constexpr qreal OPACIDADE_HOVER   = 1.0;
constexpr char  PROP_INSTALADO[]  = "hover_anim";
}

HoverAnimator::HoverAnimator(QWidget* alvo)
    : QObject(alvo), m_alvo(alvo)
{
    m_efeito = new QGraphicsOpacityEffect(alvo);
    m_efeito->setOpacity(OPACIDADE_NORMAL);
    alvo->setGraphicsEffect(m_efeito);

    m_anim = new QPropertyAnimation(m_efeito, "opacity", this);
    m_anim->setDuration(DURACAO_MS);
    m_anim->setEasingCurve(QEasingCurve::OutQuad);

    alvo->installEventFilter(this);
}

bool HoverAnimator::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == m_alvo) {
        if (ev->type() == QEvent::Enter)         animarPara(OPACIDADE_HOVER);
        else if (ev->type() == QEvent::Leave)    animarPara(OPACIDADE_NORMAL);
    }
    return QObject::eventFilter(obj, ev);
}

void HoverAnimator::animarPara(qreal alvo)
{
    if (!m_efeito || !m_anim) return;
    m_anim->stop();
    m_anim->setStartValue(m_efeito->opacity());
    m_anim->setEndValue(alvo);
    m_anim->start();
}

void aplicarHoverAnim(QWidget* widget)
{
    if (!widget) return;
    if (widget->property(PROP_INSTALADO).toBool()) return;
    widget->setProperty(PROP_INSTALADO, true);
    new HoverAnimator(widget);  // owned via parent (alvo)
}

}  // namespace apresentacao::animacoes
