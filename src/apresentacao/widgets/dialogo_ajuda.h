#pragma once

#include "modelo_ajuda.h"

#include <QDialog>

class QLineEdit;
class QRadioButton;
class QTextBrowser;
class QTreeWidget;
class QTreeWidgetItem;

namespace apresentacao {

// F30 + F30.1: janela de Ajuda com sidebar tree-view, trilhas Infantil/Adulto e busca.
// Não-modal — usuário pode deixar aberta enquanto interage com o app.
// Aberta via tecla F1 ou botão "Ajuda" no header da janela principal.
class DialogoAjuda : public QDialog {
    Q_OBJECT
public:
    explicit DialogoAjuda(QWidget* parent = nullptr);

    // Hooks para teste (não usar fora de testes).
    QTreeWidget* treeViewParaTeste() { return m_arvore; }
    QTextBrowser* browserParaTeste() { return m_browser; }
    QRadioButton* radioInfantilParaTeste() { return m_radio_infantil; }
    QRadioButton* radioAdultoParaTeste() { return m_radio_adulto; }
    QLineEdit* buscaParaTeste() { return m_busca; }

private slots:
    void aoSelecionarNo(QTreeWidgetItem* item, QTreeWidgetItem* anterior);
    void aoTrocarModo();
    void aoBuscar(const QString& texto);

private:
    void reconstruirArvore();
    void aplicarFiltroBusca(const QString& texto);
    void carregarHtmlAtual();
    // F30.3: navega para o nó de ID dado (usado por links ajuda://...)
    void navegarParaId(const QString& id);
    [[nodiscard]] ModoAjuda modoAtual() const;

    ModeloAjuda m_modelo;
    QTreeWidget* m_arvore{nullptr};
    QTextBrowser* m_browser{nullptr};
    QRadioButton* m_radio_infantil{nullptr};
    QRadioButton* m_radio_adulto{nullptr};
    QLineEdit* m_busca{nullptr};
};

} // namespace apresentacao
