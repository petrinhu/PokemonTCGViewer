#pragma once

class QWidget;

namespace apresentacao::animacoes {

// F32.1: utilitários genéricos de fade-in/out via QGraphicsOpacityEffect.
// Cancelam animação anterior se em andamento — chamar repetidamente é seguro
// (não causa "piscar"). A duração default (200ms) cobre fade-in da TelaInicial
// e overlays de loading; cross-fade de ícone usa duração específica (ver
// fadeOutPara).
//
// fadeIn:  opacity → 1.0 em N ms
// fadeOut: opacity → 0.0 em N ms
// fadeOutPara: igual fadeOut + dispara callback ao terminar (deleteLater do
//              widget overlay no cross-fade do ícone do tema, p.ex.)

void fadeIn(QWidget* widget, int duracao_ms = 200);
void fadeOut(QWidget* widget, int duracao_ms = 200);
void fadeOutEDeletar(QWidget* widget, int duracao_ms = 250);

// Como fadeIn, mas reinicia de opacity 0 (efeito "reentrar"). Útil quando
// o widget passa a ser current de um QStackedWidget — sem isso, opacity
// já em 1.0 ignoraria a animação.
void reanimar(QWidget* widget, int duracao_ms = 200);

}  // namespace apresentacao::animacoes
