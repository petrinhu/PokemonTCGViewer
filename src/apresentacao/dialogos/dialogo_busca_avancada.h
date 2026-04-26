#pragma once

#include "dominio/criterios_busca.h"

#include <QDialog>

class QCheckBox;
class QRadioButton;
class QPushButton;
class QComboBox;
class QSpinBox;
class QListWidget;
class QLabel;

namespace apresentacao {

// F34.2 — busca avançada via formulário rico, não-modal.
// Emite `aplicar(CriteriosBusca)` ao clicar [Aplicar]. AbaPesquisa
// recebe e dispara consultarCartasComCriterios.
class DialogoBuscaAvancada : public QDialog {
    Q_OBJECT
public:
    explicit DialogoBuscaAvancada(QWidget* parent = nullptr);

    [[nodiscard]] dominio::CriteriosBusca criteriosAtuais() const;

signals:
    void aplicar(const dominio::CriteriosBusca& criterios);

public slots:
    void onAplicar();
    void onLimpar();

private:
    // Bloco 2.1 — Tipo de carta
    QCheckBox* m_chk_pokemon{nullptr};
    QCheckBox* m_chk_treinador{nullptr};
    QCheckBox* m_chk_energia{nullptr};

    // Bloco 2.2 — Subtipos (chips dependentes do Tipo)
    QPushButton* m_chip_subtipo_ex{nullptr};
    QPushButton* m_chip_subtipo_mega{nullptr};
    QPushButton* m_chip_subtipo_gx{nullptr};
    QPushButton* m_chip_subtipo_v{nullptr};
    QPushButton* m_chip_subtipo_vmax{nullptr};
    QPushButton* m_chip_subtipo_vstar{nullptr};
    QPushButton* m_chip_subtipo_single{nullptr};
    QPushButton* m_chip_trainer_item{nullptr};
    QPushButton* m_chip_trainer_apoiador{nullptr};
    QPushButton* m_chip_trainer_estadio{nullptr};
    QPushButton* m_chip_trainer_equipamento{nullptr};
    QPushButton* m_chip_trainer_acespec{nullptr};
    QPushButton* m_chip_energia_basic{nullptr};
    QPushButton* m_chip_energia_special{nullptr};

    // Combinação dos subtipos: OU (qualquer um) ou E (todos)
    QRadioButton* m_op_subtipos_ou{nullptr};
    QRadioButton* m_op_subtipos_e{nullptr};

    // Bloco 2.3 — Tipos elementais
    QList<QPushButton*> m_chips_elementais;

    // Bloco 2.4 — Rotação
    QRadioButton* m_rot_standard{nullptr};
    QRadioButton* m_rot_expandido{nullptr};
    QRadioButton* m_rot_semlimites{nullptr};
    QRadioButton* m_rot_personalizado{nullptr};
    QLabel*       m_lbl_janela_standard{nullptr};
    QWidget*      m_container_letras{nullptr};
    QList<QPushButton*> m_chips_letras;

    // Bloco 2.5 — HP
    QComboBox* m_combo_hp_operador{nullptr};
    QSpinBox*  m_spin_hp_valor{nullptr};

    // Bloco 2.6 — Set / Raridade / Habilidade
    QComboBox*    m_combo_set{nullptr};
    QListWidget*  m_lista_raridades{nullptr};
    QRadioButton* m_hab_qualquer{nullptr};
    QRadioButton* m_hab_tem{nullptr};
    QRadioButton* m_hab_naotem{nullptr};

    void atualizarDependenciasTipo();
};

} // namespace apresentacao
