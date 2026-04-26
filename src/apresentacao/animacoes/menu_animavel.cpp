#include "menu_animavel.h"

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QShowEvent>

namespace apresentacao::animacoes {

namespace {
constexpr int DURACAO_MS = 200;
}

MenuAnimavel::MenuAnimavel(QWidget* parent) : QMenu(parent) { configurarEfeito(); }

MenuAnimavel::MenuAnimavel(const QString& titulo, QWidget* parent)
    : QMenu(titulo, parent) { configurarEfeito(); }

void MenuAnimavel::configurarEfeito()
{
    m_efeito = new QGraphicsOpacityEffect(this);
    m_efeito->setOpacity(0.0);
    setGraphicsEffect(m_efeito);

    m_anim = new QPropertyAnimation(m_efeito, "opacity", this);
    m_anim->setDuration(DURACAO_MS);
    m_anim->setEasingCurve(QEasingCurve::OutQuad);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
}

void MenuAnimavel::showEvent(QShowEvent* e)
{
    QMenu::showEvent(e);
    if (!m_efeito || !m_anim) return;
    m_efeito->setOpacity(0.0);
    m_anim->stop();
    m_anim->start();
}

}  // namespace apresentacao::animacoes
