#pragma once

#include <QWidget>

class QTabWidget;

namespace apresentacao {

// F35: aba placeholder para Pokémon VGC (Video Game Championships).
// 5 sub-áreas em construção, cada uma com texto explicativo do recurso planejado.
// Substituída por implementação real em futuras versões 2.0+.
class AbaVgc : public QWidget {
    Q_OBJECT
public:
    explicit AbaVgc(QWidget* parent = nullptr);

    QTabWidget* tabsParaTeste() { return m_tabs; }

private:
    QTabWidget* m_tabs{nullptr};
};

}  // namespace apresentacao
