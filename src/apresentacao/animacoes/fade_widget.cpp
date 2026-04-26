#include "fade_widget.h"

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QVariant>
#include <QWidget>

namespace apresentacao::animacoes {

namespace {

constexpr char PROP_EFEITO[] = "fade_efeito";
constexpr char PROP_ANIM[]   = "fade_anim";

QGraphicsOpacityEffect* obterOuCriarEfeito(QWidget* w)
{
    auto* efeito_existente = qobject_cast<QGraphicsOpacityEffect*>(
        w->property(PROP_EFEITO).value<QObject*>());
    if (efeito_existente) return efeito_existente;

    auto* efeito = new QGraphicsOpacityEffect(w);
    efeito->setOpacity(1.0);
    w->setGraphicsEffect(efeito);
    w->setProperty(PROP_EFEITO, QVariant::fromValue<QObject*>(efeito));
    return efeito;
}

QPropertyAnimation* obterOuCriarAnim(QWidget* w, QGraphicsOpacityEffect* efeito)
{
    auto* anim_existente = qobject_cast<QPropertyAnimation*>(
        w->property(PROP_ANIM).value<QObject*>());
    if (anim_existente) return anim_existente;

    auto* anim = new QPropertyAnimation(efeito, "opacity", w);
    anim->setEasingCurve(QEasingCurve::OutQuad);
    w->setProperty(PROP_ANIM, QVariant::fromValue<QObject*>(anim));
    return anim;
}

void rodar(QWidget* widget, qreal alvo, int duracao_ms)
{
    if (!widget) return;
    auto* efeito = obterOuCriarEfeito(widget);
    auto* anim   = obterOuCriarAnim(widget, efeito);
    anim->stop();
    anim->setDuration(duracao_ms);
    anim->setStartValue(efeito->opacity());
    anim->setEndValue(alvo);
    anim->start();
}

}  // namespace

void fadeIn(QWidget* widget, int duracao_ms)  { rodar(widget, 1.0, duracao_ms); }
void fadeOut(QWidget* widget, int duracao_ms) { rodar(widget, 0.0, duracao_ms); }

void reanimar(QWidget* widget, int duracao_ms)
{
    if (!widget) return;
    auto* efeito = obterOuCriarEfeito(widget);
    auto* anim   = obterOuCriarAnim(widget, efeito);
    anim->stop();
    efeito->setOpacity(0.0);
    anim->setDuration(duracao_ms);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->start();
}

void fadeOutEDeletar(QWidget* widget, int duracao_ms)
{
    if (!widget) return;
    auto* efeito = obterOuCriarEfeito(widget);
    auto* anim   = obterOuCriarAnim(widget, efeito);
    anim->stop();
    anim->setDuration(duracao_ms);
    anim->setStartValue(efeito->opacity());
    anim->setEndValue(0.0);
    QObject::connect(anim, &QPropertyAnimation::finished, widget, [widget]() {
        widget->deleteLater();
    });
    anim->start();
}

}  // namespace apresentacao::animacoes
