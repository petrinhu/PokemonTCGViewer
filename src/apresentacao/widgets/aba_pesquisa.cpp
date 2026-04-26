#include "aba_pesquisa.h"
#include "grid_cartas.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/animacao_hover.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QDebug>

namespace apresentacao {

AbaPesquisa::AbaPesquisa(
    std::shared_ptr<dominio::IServicoConsultaCartas> servico,
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent)
    , m_servico(std::move(servico))
    , m_cliente(cliente)
    , m_cache(cache)
{
    configurarLayout();
}

QLayout* AbaPesquisa::criarBarraBusca()
{
    auto* layout = new QHBoxLayout();
    layout->setSpacing(6);

    m_campo_pesquisa = new QLineEdit(this);
    m_campo_pesquisa->setPlaceholderText(tr("Pesquisar carta por nome (mín. 3 caracteres)..."));
    m_campo_pesquisa->setMinimumHeight(40);
    m_campo_pesquisa->setToolTip(
        "Digite ao menos 3 caracteres do nome (busca por substring) e "
        "pressione Enter ou clique em Buscar");
    connect(m_campo_pesquisa, &QLineEdit::returnPressed, this, &AbaPesquisa::pesquisar);

    m_btn_buscar = new QPushButton(tr("Buscar"), this);
    m_btn_buscar->setObjectName("primary");
    m_btn_buscar->setMinimumHeight(40);
    m_btn_buscar->setMinimumWidth(90);
    m_btn_buscar->setToolTip(tr("Buscar cartas pelo nome digitado"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_buscar);
    connect(m_btn_buscar, &QPushButton::clicked, this, &AbaPesquisa::pesquisar);

    m_btn_stop = new QPushButton(tr("Stop"), this);
    m_btn_stop->setObjectName("danger");
    m_btn_stop->setMinimumHeight(40);
    m_btn_stop->setMinimumWidth(70);
    m_btn_stop->setEnabled(false);
    m_btn_stop->setToolTip(tr("Cancelar busca em andamento e exibir só o que já carregou"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_stop);
    connect(m_btn_stop, &QPushButton::clicked, this, &AbaPesquisa::pararBusca);

    m_btn_reload = new QPushButton("⟳", this);
    m_btn_reload->setObjectName("reload");
    m_btn_reload->setFixedSize(40, 40);
    m_btn_reload->setToolTip(tr("Recarregar última busca"));
    connect(m_btn_reload, &QPushButton::clicked, this, &AbaPesquisa::pesquisar);

    layout->addWidget(m_campo_pesquisa);
    layout->addWidget(m_btn_buscar);
    layout->addWidget(m_btn_stop);
    layout->addWidget(m_btn_reload);
    return layout;
}

QLayout* AbaPesquisa::criarChipsFiltro()
{
    auto* layout = new QHBoxLayout();
    layout->setSpacing(6);
    layout->setContentsMargins(0, 0, 0, 0);

    auto criarChip = [&](const QString& label) -> QPushButton* {
        auto* btn = new QPushButton(label, this);
        btn->setObjectName("chip");
        btn->setCheckable(true);
        btn->setFixedHeight(28);
        apresentacao::animacoes::aplicarHoverAnim(btn);
        connect(btn, &QPushButton::toggled, this, &AbaPesquisa::aplicarFiltros);
        return btn;
    };

    m_filtro_ex     = criarChip("EX");
    m_filtro_mega   = criarChip("Mega");
    m_filtro_gx     = criarChip("GX");
    m_filtro_v      = criarChip("V / VMAX");
    m_filtro_single = criarChip("Single Prizer");

    m_filtro_ex    ->setToolTip(tr("Filtrar cartas com mecânica EX ou ex"));
    m_filtro_mega  ->setToolTip(tr("Filtrar cartas Mega"));
    m_filtro_gx    ->setToolTip(tr("Filtrar cartas GX"));
    m_filtro_v     ->setToolTip(tr("Filtrar cartas V, VMAX e VSTAR"));
    m_filtro_single->setToolTip(tr("Filtrar Single Prize — cartas sem mecânica especial de múltiplos prêmios"));

    layout->addWidget(m_filtro_ex);
    layout->addWidget(m_filtro_mega);
    layout->addWidget(m_filtro_gx);
    layout->addWidget(m_filtro_v);
    layout->addWidget(m_filtro_single);
    layout->addStretch();
    return layout;
}

void AbaPesquisa::configurarLayout()
{
    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(6);

    layoutPrincipal->addLayout(criarBarraBusca());
    layoutPrincipal->addLayout(criarChipsFiltro());

    m_lbl_status = new QLabel(this);
    m_lbl_status->setFixedHeight(20);
    m_lbl_status->hide();
    layoutPrincipal->addWidget(m_lbl_status);

    m_grid = new GridCartas(m_cliente, m_cache, this);
    connect(m_grid, &GridCartas::cartaClicada, this, &AbaPesquisa::cartaSelecionada);
    layoutPrincipal->addWidget(m_grid);

    QWidget::setTabOrder(m_campo_pesquisa, m_btn_buscar);
    QWidget::setTabOrder(m_btn_buscar,     m_btn_stop);
    QWidget::setTabOrder(m_btn_stop,       m_btn_reload);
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

        // Os chips filtram MECÂNICAS DE POKÉMON (ex/Mega/GX/V/Single Prize).
        // Cartas Trainer e Energy não têm essas mecânicas — passam direto.
        if (c.supertipo != QStringLiteral("Pokémon")) {
            filtradas.append(c); continue;
        }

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
    if (!consulta.isEmpty() && consulta.size() < 3) {
        mostrarStatus("Digite pelo menos 3 caracteres.", true);
        return;
    }

    m_lbl_status->hide();
    m_cartas_atuais.clear();
    m_grid->limpar();
    m_grid->mostrarCarregando("Buscando cartas...");

    m_btn_buscar->setEnabled(false);
    m_btn_reload->setEnabled(false);
    m_btn_stop  ->setEnabled(true);

    m_servico->consultarCartas(consulta,
        [self = QPointer<AbaPesquisa>(this)](QVector<dominio::CartaPokemon> cartas, QString erro) {
            if (!self) return;
            self->m_btn_buscar->setEnabled(true);
            self->m_btn_reload->setEnabled(true);
            self->m_btn_stop  ->setEnabled(false);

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

void AbaPesquisa::pararBusca()
{
    // Cancela GETs em vôo (consulta da API + imagens já disparadas no grid).
    // O callback de consultarCartas pode ainda chegar com erro de aborto e
    // restaurará os botões; aqui já restauramos preventivamente para o caso
    // de o callback chegar antes (síncrono).
    m_cliente.cancelarPendentes();
    m_grid->esconderCarregando();
    m_btn_buscar->setEnabled(true);
    m_btn_reload->setEnabled(true);
    m_btn_stop  ->setEnabled(false);
    mostrarStatus("Busca cancelada.", false);
}

} // namespace apresentacao
