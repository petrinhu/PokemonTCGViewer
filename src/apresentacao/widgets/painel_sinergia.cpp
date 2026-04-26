#include "painel_sinergia.h"

#include "apresentacao/animacoes/animacao_hover.h"
#include "apresentacao/animacoes/fade_widget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QListWidget>
#include <QListWidgetItem>

namespace apresentacao {

PainelSinergia::PainelSinergia(
    std::shared_ptr<dominio::IServicoSinergia> servico,
    QWidget* parent)
    : QWidget(parent)
    , m_servico(std::move(servico))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* titulo = new QLabel(QStringLiteral("Sinergia — sugestões"), this);
    titulo->setObjectName("tituloSinergia");
    root->addWidget(titulo);

    auto* linha_formato = new QHBoxLayout();
    linha_formato->addWidget(new QLabel(QStringLiteral("Formato:"), this));
    m_combo_formato = new QComboBox(this);
    m_combo_formato->addItem(QStringLiteral("Standard"),
        static_cast<int>(dominio::FormatoLegal::Standard));
    m_combo_formato->addItem(QStringLiteral("Expanded"),
        static_cast<int>(dominio::FormatoLegal::Expanded));
    m_combo_formato->addItem(QStringLiteral("Sem filtro"),
        static_cast<int>(dominio::FormatoLegal::SemFiltro));
    linha_formato->addWidget(m_combo_formato, 1);
    root->addLayout(linha_formato);

    m_lbl_pivots = new QLabel(this);
    root->addWidget(m_lbl_pivots);

    m_btn_sugerir = new QPushButton(QStringLiteral("Sugerir cartas"), this);
    m_btn_sugerir->setObjectName("primary");
    m_btn_sugerir->setEnabled(false);
    apresentacao::animacoes::aplicarHoverAnim(m_btn_sugerir);
    root->addWidget(m_btn_sugerir);

    m_stack = new QStackedWidget(this);
    m_lbl_vazio       = new QLabel(QStringLiteral(
        "Marque 1-3 cartas no deck para ver sugestões."), this);
    m_lbl_vazio->setWordWrap(true);
    m_lbl_carregando  = new QLabel(QStringLiteral(
        "Analisando até 30 decks..."), this);
    m_lbl_erro        = new QLabel(this);
    m_lbl_erro->setWordWrap(true);
    m_lista_sugestoes = new QListWidget(this);

    m_stack->addWidget(m_lbl_vazio);
    m_stack->addWidget(m_lbl_carregando);
    m_stack->addWidget(m_lbl_erro);
    m_stack->addWidget(m_lista_sugestoes);

    root->addWidget(m_stack, 1);

    connect(m_btn_sugerir, &QPushButton::clicked,
            this, &PainelSinergia::simularClicarSugerir);
    connect(m_lista_sugestoes, &QListWidget::itemClicked, this,
        [this](QListWidgetItem* item) {
            const int idx = item->data(Qt::UserRole).toInt();
            if (idx >= 0 && idx < m_sugestoes.size())
                emit cartaSelecionadaParaPopover(m_sugestoes[idx].carta);
        });

    atualizarLabelPivots();
    mostrarEstado(Estado::Vazio);
}

void PainelSinergia::setPivots(const QStringList& carta_ids) {
    m_pivots = carta_ids;
    m_btn_sugerir->setEnabled(!m_pivots.isEmpty());
    atualizarLabelPivots();
}

void PainelSinergia::atualizarLabelPivots() {
    m_lbl_pivots->setText(QString("Pivots: %1/3 marcados").arg(m_pivots.size()));
}

void PainelSinergia::mostrarEstado(Estado e) {
    m_estado = e;
    switch (e) {
        case Estado::Vazio:      m_stack->setCurrentWidget(m_lbl_vazio);      break;
        case Estado::Carregando:
            m_stack->setCurrentWidget(m_lbl_carregando);
            apresentacao::animacoes::reanimar(m_lbl_carregando, 200);
            break;
        case Estado::Erro:
            m_stack->setCurrentWidget(m_lbl_erro);
            apresentacao::animacoes::reanimar(m_lbl_erro, 200);
            break;
        case Estado::Resultados:
            m_stack->setCurrentWidget(m_lista_sugestoes);
            apresentacao::animacoes::reanimar(m_lista_sugestoes, 200);
            break;
    }
}

dominio::FormatoLegal PainelSinergia::formatoSelecionado() const {
    return static_cast<dominio::FormatoLegal>(m_combo_formato->currentData().toInt());
}

void PainelSinergia::simularSelecionarFormato(dominio::FormatoLegal f) {
    const int idx = m_combo_formato->findData(static_cast<int>(f));
    if (idx >= 0) m_combo_formato->setCurrentIndex(idx);
}

void PainelSinergia::simularClicarSugerir() {
    if (m_pivots.isEmpty()) return;

    dominio::ParametrosSinergia params;
    params.carta_ids_pivots = m_pivots;
    params.formato          = formatoSelecionado();

    mostrarEstado(Estado::Carregando);

    m_servico->sugerir(params,
        [this](QVector<dominio::SugestaoSinergia> sugs, QString erro) {
            if (!erro.isEmpty()) {
                m_lbl_erro->setText(erro);
                mostrarEstado(Estado::Erro);
                return;
            }
            m_sugestoes = sugs;
            renderizarSugestoes();
            mostrarEstado(Estado::Resultados);
        });
}

void PainelSinergia::renderizarSugestoes() {
    m_lista_sugestoes->clear();
    for (int i = 0; i < m_sugestoes.size(); ++i) {
        const auto& s = m_sugestoes[i];
        const int pct       = static_cast<int>(s.freq_decks * 100.0 + 0.5);
        const double copias = s.copias_medio;
        auto* item = new QListWidgetItem(
            QString("%1\n%2%   ·   %3× típico")
                .arg(s.carta.nome)
                .arg(pct)
                .arg(copias, 0, 'f', 1));
        item->setData(Qt::UserRole, i);
        m_lista_sugestoes->addItem(item);
    }
}

} // namespace apresentacao
