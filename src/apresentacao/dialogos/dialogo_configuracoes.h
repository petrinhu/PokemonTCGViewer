#pragma once

#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QGroupBox>
#include <QListWidget>
#include <QRadioButton>
#include <QButtonGroup>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>

namespace apresentacao {

// Diálogo de configurações: APIs + Aparência.
// Aparência aplica imediatamente (não atrelado a Salvar/Cancelar) — espelha o
// comportamento do botão #themeBtn da janela principal.
class DialogoConfiguracoes : public QDialog {
    Q_OBJECT
public:
    explicit DialogoConfiguracoes(
        dominio::IGerenciadorChaves& chaves,
        QWidget* parent = nullptr
    );

    bool estaModificado() const;

protected:
    void changeEvent(QEvent* e) override;
    void reject() override;
    void closeEvent(QCloseEvent* e) override;

private slots:
    void salvar();
    void limparChave(const QString& id_servico);

private:
    // F31: detecta troca em m_combo_idioma, persiste e dispara restart.
    // Retorna true se o app está reiniciando (caller deve sair sem accept).
    bool verificarTrocaIdioma();

private:
    struct Snapshot {
        bool    tem_chave_limitless{false};
        QString idioma;
    };
    Snapshot m_snapshot;
    void tirarSnapshot();
    void atualizarBotaoAplicar();
    void atualizarBadges();

    void configurarLayout();
    void retranslateUi();
    void carregarChavesSalvas();
    void sincronizarRadioComModo();

    // F40: páginas do QStackedWidget
    QWidget* criarPaginaApis();
    QWidget* criarPaginaAparencia();
    QWidget* criarPaginaRegulacao();
    QWidget* criarPaginaIdioma();
    QWidget* criarPaginaStub(const QString& titulo);

    // F40: slots adicionais
    void aplicar();
    void restaurarPadroes();

    dominio::IGerenciadorChaves& m_chaves;

    // Limitless TCG
    QLineEdit* m_campo_limitless{nullptr};
    QLabel*    m_status_limitless{nullptr};

    // Aparência (F32)
    QGroupBox*    m_grupo_aparencia{nullptr};
    QLabel*       m_lbl_aparencia_descricao{nullptr};
    QRadioButton* m_radio_claro{nullptr};
    QRadioButton* m_radio_escuro{nullptr};
    QRadioButton* m_radio_auto{nullptr};
    QButtonGroup* m_grupo_radio_aparencia{nullptr};

    // Idioma (F31) — toggle com restart obrigatório
    QGroupBox* m_grupo_idioma{nullptr};
    QLabel*    m_lbl_idioma{nullptr};
    QComboBox* m_combo_idioma{nullptr};

    // Regulação Standard (F37) — janela de marcas válidas calculada live
    QGroupBox* m_grupo_regulacao{nullptr};
    QLabel*    m_lbl_regulacao_atual{nullptr};
    QLineEdit* m_campo_regulacao_atual{nullptr};
    QLabel*    m_lbl_regulacao_anteriores{nullptr};
    QSpinBox*  m_spin_regulacao_anteriores{nullptr};
    QLabel*    m_lbl_regulacao_janela{nullptr};
    QLineEdit* m_campo_regulacao_janela{nullptr};

    // Labels que mudam com idioma — referenciados em retranslateUi (A2)
    QGroupBox* m_grupo_info{nullptr};
    QLabel*    m_lbl_tcgdex{nullptr};
    QLabel*    m_lbl_scrydex{nullptr};
    QGroupBox* m_grupo_limitless{nullptr};
    QLabel*    m_lbl_limitless_nota{nullptr};
    QPushButton* m_btn_salvar{nullptr};
    QPushButton* m_btn_cancelar{nullptr};
    QPushButton* m_btn_limpar_limitless{nullptr};

    // F40: sidebar + stack
    QListWidget*    m_sidebar{nullptr};
    QStackedWidget* m_stack_paginas{nullptr};

    // F40: rodapé padronizado
    QPushButton* m_btn_restaurar{nullptr};
    QPushButton* m_btn_aplicar{nullptr};
    QPushButton* m_btn_ok{nullptr};

    // F40: busca Ctrl+F
    QLineEdit*   m_campo_busca{nullptr};
};

} // namespace apresentacao
