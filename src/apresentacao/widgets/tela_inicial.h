#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>

namespace apresentacao {

class TelaInicial : public QWidget {
    Q_OBJECT
public:
    explicit TelaInicial(QWidget* parent = nullptr);

signals:
    void pesquisarSolicitado(const QString& consulta);
    void abrirDeckbuilder();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void configurar();
    void posicionarWidgets();
    void aoSubmeter();

    QWidget*     m_container_busca{nullptr};
    QLineEdit*   m_campo{nullptr};
    QLabel*      m_texto_bv{nullptr};
    QPixmap      m_splash;
    QPushButton* m_btn_deckbuilder{nullptr};
};

} // namespace apresentacao
