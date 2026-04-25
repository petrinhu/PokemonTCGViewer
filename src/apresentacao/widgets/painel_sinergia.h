#pragma once

#include "dominio/entidades/sugestao_sinergia.h"
#include "dominio/entidades/parametros_sinergia.h"
#include "dominio/interfaces/i_servico_sinergia.h"

#include <QWidget>
#include <QStringList>
#include <memory>

class QLabel;
class QPushButton;
class QComboBox;
class QListWidget;
class QStackedWidget;

namespace apresentacao {

class PainelSinergia : public QWidget {
    Q_OBJECT
public:
    enum class Estado { Vazio, Carregando, Erro, Resultados };

    explicit PainelSinergia(
        std::shared_ptr<dominio::IServicoSinergia> servico,
        QWidget* parent = nullptr);

    void setPivots(const QStringList& carta_ids);
    QStringList pivots() const { return m_pivots; }

    Estado estado() const { return m_estado; }
    QVector<dominio::SugestaoSinergia> sugestoes() const { return m_sugestoes; }

    void simularClicarSugerir();
    dominio::FormatoLegal formatoSelecionado() const;
    void simularSelecionarFormato(dominio::FormatoLegal f);

signals:
    void cartaSelecionadaParaPopover(const dominio::CartaPokemon& carta);

private:
    void atualizarLabelPivots();
    void mostrarEstado(Estado e);
    void renderizarSugestoes();

    std::shared_ptr<dominio::IServicoSinergia> m_servico;
    QStringList                                m_pivots;
    QVector<dominio::SugestaoSinergia>         m_sugestoes;
    Estado                                     m_estado{Estado::Vazio};

    QLabel*         m_lbl_pivots{nullptr};
    QComboBox*      m_combo_formato{nullptr};
    QPushButton*    m_btn_sugerir{nullptr};
    QStackedWidget* m_stack{nullptr};
    QLabel*         m_lbl_vazio{nullptr};
    QLabel*         m_lbl_carregando{nullptr};
    QLabel*         m_lbl_erro{nullptr};
    QListWidget*    m_lista_sugestoes{nullptr};
};

} // namespace apresentacao
