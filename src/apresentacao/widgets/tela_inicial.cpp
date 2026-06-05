#include "tela_inicial.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/animacao_hover.h"
#include "apresentacao/dialogos/dialogo_busca_avancada.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>

namespace apresentacao {

TelaInicial::TelaInicial(QWidget* parent)
    : QWidget(parent)
{
    m_splash.load(":/splash/pikachu_splash.png");
    configurar();
}

void TelaInicial::configurar()
{
    // ── Container da barra de busca ───────────────────────────────────────────
    m_container_busca = new QWidget(this);
    m_container_busca->setObjectName("splashSearch");

    auto* layout = new QHBoxLayout(m_container_busca);
    layout->setContentsMargins(12, 0, 8, 0);
    layout->setSpacing(8);

    auto* icone = new QLabel("🔍", m_container_busca);
    icone->setStyleSheet("font-size: 16px; background: transparent;");

    m_campo = new QLineEdit(m_container_busca);
    m_campo->setPlaceholderText(tr("Pesquisar carta por nome..."));
    m_campo->setAccessibleName(tr("Pesquisar carta por nome"));
    m_campo->setFrame(false);
    m_campo->setStyleSheet("background: transparent; font-size: 15px;");
    connect(m_campo, &QLineEdit::returnPressed, this, &TelaInicial::aoSubmeter);

    auto* btn = new QPushButton(tr("Buscar"), m_container_busca);
    btn->setObjectName("primary");
    btn->setFixedHeight(36);
    apresentacao::animacoes::aplicarHoverAnim(btn);
    connect(btn, &QPushButton::clicked, this, &TelaInicial::aoSubmeter);

    auto* btn_avancada = new QPushButton(tr("Avançada…"), m_container_busca);
    btn_avancada->setObjectName("secondary");
    btn_avancada->setFixedHeight(36);
    btn_avancada->setToolTip(tr("Abrir busca avançada com filtros estruturados"));
    apresentacao::animacoes::aplicarHoverAnim(btn_avancada);
    connect(btn_avancada, &QPushButton::clicked, this, [this]() {
        auto* dlg = new apresentacao::DialogoBuscaAvancada(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        connect(dlg, &apresentacao::DialogoBuscaAvancada::aplicar,
                this, &TelaInicial::buscarComCriteriosSolicitado);
        dlg->open();
    });

    layout->addWidget(icone);
    layout->addWidget(m_campo, 1);
    layout->addWidget(btn);
    layout->addWidget(btn_avancada);

    // ── Texto de boas-vindas ──────────────────────────────────────────────────
    m_texto_bv = new QLabel(this);
    const QString branco = tema::branco();
    m_texto_bv->setText(
        tr("<span style='font-size:28px;font-weight:700;color:%1;'>Bem-vindo ao</span><br>"
           "<span style='font-size:28px;font-weight:700;color:%1;'>Pokemon TCG</span><br>"
           "<span style='font-size:28px;font-weight:700;color:%1;'>Viewer</span>",
           "splash inicial — texto de boas-vindas em 3 linhas")
        .arg(branco));
    m_texto_bv->setTextFormat(Qt::RichText);
    m_texto_bv->setWordWrap(false);
    m_texto_bv->setAttribute(Qt::WA_TranslucentBackground);
    m_texto_bv->setStyleSheet("background: transparent;");

    m_campo->setFocus();
}

void TelaInicial::aoSubmeter()
{
    const QString consulta = m_campo->text().trimmed();
    m_campo->clear();
    emit pesquisarSolicitado(consulta);
}

void TelaInicial::paintEvent(QPaintEvent*)
{
    QPainter p(this);

    // Fundo escuro base (caso a imagem não cubra tudo)
    p.fillRect(rect(), QColor(tema::fundo()));

    if (!m_splash.isNull()) {
        // Escalar para cobrir todo o widget mantendo proporção (cover)
        const QSize sz  = m_splash.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
        const QPoint pt = QPoint((width() - sz.width()) / 2,
                                  (height() - sz.height()) / 2);
        p.drawPixmap(pt, m_splash.scaled(sz, Qt::IgnoreAspectRatio,
                                          Qt::SmoothTransformation));
    }

    // Gradiente escuro no terço inferior para legibilidade do texto
    QLinearGradient grad(0, height() * 0.5, 0, height());
    grad.setColorAt(0.0, QColor(0, 0, 0, 0));
    grad.setColorAt(1.0, QColor(0, 0, 0, 160));
    p.fillRect(rect(), grad);
}

void TelaInicial::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    posicionarWidgets();
}

void TelaInicial::posicionarWidgets()
{
    if (width() == 0 || height() == 0) return;

    // Barra de busca: 60% da largura, centralizada horizontalmente, y ≈ 38%
    const int searchW = int(width() * 0.60);
    const int searchH = 52;
    const int searchX = (width() - searchW) / 2;
    const int searchY = int(height() * 0.38);
    m_container_busca->setGeometry(searchX, searchY, searchW, searchH);

    // Texto: margem esquerda 6%, y ≈ 64%
    const int textX = int(width() * 0.06);
    const int textY = int(height() * 0.62);
    const int textW = int(width() * 0.40);
    const int textH = int(height() * 0.32);
    m_texto_bv->setGeometry(textX, textY, textW, textH);
}

} // namespace apresentacao
