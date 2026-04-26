#pragma once

#include <QWidget>

class QStackedWidget;

namespace apresentacao {

// F35: página placeholder para Pokémon VGC (Video Game Championships).
// 5 sub-páginas em construção, navegáveis via slots públicos (chamados pelos
// botões/menus VGC da JanelaPrincipal). Cada sub-página será substituída por
// implementação real em versões 2.0+.
class AbaVgc : public QWidget {
    Q_OBJECT
public:
    explicit AbaVgc(QWidget* parent = nullptr);

public slots:
    void mostrarVisaoGeral();
    void mostrarRegras();
    void mostrarEquipe();
    void mostrarEstrategias();
    void mostrarRecursosApp();

    QStackedWidget* stackParaTeste() { return m_stack; }

private:
    QStackedWidget* m_stack{nullptr};
    int m_idx_visao{0};
    int m_idx_regras{0};
    int m_idx_equipe{0};
    int m_idx_estrategias{0};
    int m_idx_recursos{0};
};

}  // namespace apresentacao
