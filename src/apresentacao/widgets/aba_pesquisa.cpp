#include "aba_pesquisa.h"
#include "grid_cartas.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QDebug>

namespace apresentacao {

AbaPesquisa::AbaPesquisa(
    std::shared_ptr<servico::ServicoConsultaCartas> servico,
    infraestrutura::ClienteHttp& cliente,
    infraestrutura::GerenciadorCacheCartas& cache,
    QWidget* parent)
    : QWidget(parent)
    , m_servico(std::move(servico))
    , m_cliente(cliente)
    , m_cache(cache)
{
    configurarLayout();
}

void AbaPesquisa::configurarLayout()
{
    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(6);

    // ── Barra de pesquisa ─────────────────────────────────────────────────
    auto* layoutTopo = new QHBoxLayout();
    layoutTopo->setSpacing(6);

    m_campo_pesquisa = new QLineEdit(this);
    m_campo_pesquisa->setPlaceholderText("Pesquisar carta por nome...");
    m_campo_pesquisa->setMinimumHeight(40);
    m_campo_pesquisa->setToolTip("Digite o nome da carta e pressione Enter ou clique em Buscar");
    connect(m_campo_pesquisa, &QLineEdit::returnPressed,
            this, &AbaPesquisa::pesquisar);

    m_btn_buscar = new QPushButton("Buscar", this);
    m_btn_buscar->setObjectName("primary");
    m_btn_buscar->setMinimumHeight(40);
    m_btn_buscar->setMinimumWidth(90);
    m_btn_buscar->setToolTip("Buscar cartas pelo nome digitado");
    connect(m_btn_buscar, &QPushButton::clicked,
            this, &AbaPesquisa::pesquisar);

    m_btn_reload = new QPushButton("⟳", this);
    m_btn_reload->setObjectName("reload");
    m_btn_reload->setFixedSize(40, 40);
    m_btn_reload->setToolTip("Recarregar última busca");
    connect(m_btn_reload, &QPushButton::clicked,
            this, &AbaPesquisa::pesquisar);

    layoutTopo->addWidget(m_campo_pesquisa);
    layoutTopo->addWidget(m_btn_buscar);
    layoutTopo->addWidget(m_btn_reload);
    layoutPrincipal->addLayout(layoutTopo);

    // ── Chips de filtro ───────────────────────────────────────────────────
    auto* layoutChips = new QHBoxLayout();
    layoutChips->setSpacing(6);
    layoutChips->setContentsMargins(0, 0, 0, 0);

    auto criarChip = [&](const QString& label) -> QPushButton* {
        auto* btn = new QPushButton(label, this);
        btn->setObjectName("chip");
        btn->setCheckable(true);
        btn->setFixedHeight(28);
        connect(btn, &QPushButton::toggled,
                this, &AbaPesquisa::aplicarFiltros);
        return btn;
    };

    m_filtro_ex     = criarChip("EX");
    m_filtro_mega   = criarChip("Mega");
    m_filtro_gx     = criarChip("GX");
    m_filtro_v      = criarChip("V / VMAX");
    m_filtro_single = criarChip("Single Prizer");

    m_filtro_ex    ->setToolTip("Filtrar cartas com mecânica EX ou ex");
    m_filtro_mega  ->setToolTip("Filtrar cartas Mega");
    m_filtro_gx    ->setToolTip("Filtrar cartas GX");
    m_filtro_v     ->setToolTip("Filtrar cartas V, VMAX e VSTAR");
    m_filtro_single->setToolTip("Filtrar Single Prize — cartas sem mecânica especial de múltiplos prêmios");

    layoutChips->addWidget(m_filtro_ex);
    layoutChips->addWidget(m_filtro_mega);
    layoutChips->addWidget(m_filtro_gx);
    layoutChips->addWidget(m_filtro_v);
    layoutChips->addWidget(m_filtro_single);
    layoutChips->addStretch();
    layoutPrincipal->addLayout(layoutChips);

    // ── Label de status ───────────────────────────────────────────────────
    m_lbl_status = new QLabel(this);
    m_lbl_status->setFixedHeight(20);
    m_lbl_status->hide();
    layoutPrincipal->addWidget(m_lbl_status);

    // ── Grid de cartas ────────────────────────────────────────────────────
    m_grid = new GridCartas(m_cliente, m_cache, this);
    connect(m_grid, &GridCartas::cartaClicada,
            this, &AbaPesquisa::cartaSelecionada);
    layoutPrincipal->addWidget(m_grid);

    // C7 — ordem de navegação por teclado
    QWidget::setTabOrder(m_campo_pesquisa, m_btn_buscar);
    QWidget::setTabOrder(m_btn_buscar,     m_btn_reload);
    QWidget::setTabOrder(m_btn_reload,     m_filtro_ex);
    QWidget::setTabOrder(m_filtro_ex,      m_filtro_mega);
    QWidget::setTabOrder(m_filtro_mega,    m_filtro_gx);
    QWidget::setTabOrder(m_filtro_gx,      m_filtro_v);
    QWidget::setTabOrder(m_filtro_v,       m_filtro_single);
}

void AbaPesquisa::aplicarFiltros()
{
    if (m_cartas_atuais.isEmpty()) return;

    const bool filtEx     = m_filtro_ex->isChecked();
    const bool filtMega   = m_filtro_mega->isChecked();
    const bool filtGx     = m_filtro_gx->isChecked();
    const bool filtV      = m_filtro_v->isChecked();
    const bool filtSingle = m_filtro_single->isChecked();
    const bool algumAtivo = filtEx || filtMega || filtGx || filtV || filtSingle;

    if (!algumAtivo) {
        m_grid->exibirCartas(m_cartas_atuais);
        mostrarStatus(
            QString("%1 carta(s) encontrada(s)").arg(m_cartas_atuais.size()), false);
        return;
    }

    QVector<dominio::CartaPokemon> filtradas;
    for (const auto& c : m_cartas_atuais) {
        const QString& n = c.nome;
        const QString subs = c.subtipos.join(" ");

        // "ex" minúsculo (Scarlet/Violet): "Pikachu ex"
        // "EX" maiúsculo (era EX/XY):     "Charizard-EX", "Charizard EX"
        if (filtEx && (n.contains("-ex", Qt::CaseInsensitive)
                    || n.contains(" ex", Qt::CaseInsensitive)
                    || subs.contains("ex", Qt::CaseInsensitive))) {
            filtradas.append(c); continue;
        }
        if (filtMega && (n.startsWith("M ", Qt::CaseSensitive)
                      || subs.contains("Mega", Qt::CaseInsensitive))) {
            filtradas.append(c); continue;
        }
        if (filtGx && (n.contains("-GX", Qt::CaseInsensitive)
                    || subs.contains("GX", Qt::CaseInsensitive))) {
            filtradas.append(c); continue;
        }
        if (filtV && (n.endsWith(" V",     Qt::CaseSensitive)
                   || n.contains(" VMAX",  Qt::CaseInsensitive)
                   || n.contains(" VSTAR", Qt::CaseInsensitive)
                   || subs.contains("VMAX", Qt::CaseInsensitive))) {
            filtradas.append(c); continue;
        }
        if (filtSingle) {
            const bool multiPrize =
                n.contains("-ex",   Qt::CaseInsensitive) ||
                n.contains(" ex",   Qt::CaseInsensitive) ||
                n.contains("-GX",   Qt::CaseInsensitive) ||
                n.endsWith(" V",    Qt::CaseSensitive)   ||
                n.contains(" VMAX", Qt::CaseInsensitive) ||
                n.contains(" VSTAR",Qt::CaseInsensitive) ||
                n.startsWith("M ",  Qt::CaseSensitive);
            if (!multiPrize) { filtradas.append(c); continue; }
        }
    }

    m_grid->exibirCartas(filtradas);
    mostrarStatus(
        QString("%1 carta(s) filtrada(s)").arg(filtradas.size()), false);
}

void AbaPesquisa::mostrarStatus(const QString& mensagem, bool erro)
{
    m_lbl_status->setText(mensagem);
    m_lbl_status->setStyleSheet(
        QString("color: %1; font-size: 12px;")
            .arg(erro ? tema::negativo() : tema::positivo()));
    m_lbl_status->show();

    if (!erro) {
        QTimer::singleShot(6000, m_lbl_status, [this]() {
            m_lbl_status->hide();
        });
    }
}

void AbaPesquisa::pesquisarExterno(const QString& consulta)
{
    m_campo_pesquisa->setText(consulta);
    pesquisar();
}

void AbaPesquisa::pesquisar()
{
    if (!m_btn_buscar->isEnabled()) return;

    const QString consulta = m_campo_pesquisa->text().trimmed();
    m_lbl_status->hide();
    m_cartas_atuais.clear();
    m_grid->limpar();
    m_grid->mostrarCarregando("Buscando cartas...");

    m_btn_buscar->setEnabled(false);
    m_btn_reload->setEnabled(false);

    m_servico->consultarCartas(consulta, 1, 50,
        [self = QPointer<AbaPesquisa>(this)](QVector<dominio::CartaPokemon> cartas, QString erro) {
            if (!self) return;
            self->m_btn_buscar->setEnabled(true);
            self->m_btn_reload->setEnabled(true);

            if (!erro.isEmpty()) {
                qWarning() << "AbaPesquisa: erro na pesquisa:" << erro;
                self->m_grid->esconderCarregando();
                self->mostrarStatus("Erro: " + erro, true);
                return;
            }
            qDebug() << "AbaPesquisa: recebidas" << cartas.size() << "cartas";

            if (cartas.isEmpty()) {
                self->m_grid->esconderCarregando();
                self->mostrarStatus("Nenhuma carta encontrada.", false);
                return;
            }

            self->m_cartas_atuais = cartas;
            self->aplicarFiltros();
        });
}

} // namespace apresentacao
