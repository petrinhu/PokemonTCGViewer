#include "aba_pesquisa.h"
#include "grid_cartas.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/animacao_hover.h"
#include "apresentacao/dialogos/dialogo_busca_avancada.h"
#include "dominio/filtros_client.h"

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

    // F34.1 — autocomplete via QCompleter populado do cache local.
    // QCompleter filtra in-process sobre QStringListModel, sem ida à rede.
    m_modelo_completer = new QStringListModel(this);
    m_modelo_completer->setStringList(m_cache.listarNomesConhecidos());
    m_completer = new QCompleter(m_modelo_completer, this);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);
    m_completer->setFilterMode(Qt::MatchContains);
    m_campo_pesquisa->setCompleter(m_completer);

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
    // F42 B4: Esc cancela a busca em andamento (semântica universal de "parar").
    m_btn_stop->setShortcut(QKeySequence(Qt::Key_Escape));
    m_btn_stop->setToolTip(tr("Cancelar busca em andamento e exibir só o que já carregou — Esc"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_stop);
    connect(m_btn_stop, &QPushButton::clicked, this, &AbaPesquisa::pararBusca);

    m_btn_reload = new QPushButton("⟳", this);
    m_btn_reload->setObjectName("reload");
    m_btn_reload->setFixedSize(40, 40);
    // F42 B6: F5 canônico para refresh.
    m_btn_reload->setShortcut(QKeySequence::Refresh);
    m_btn_reload->setToolTip(tr("Recarregar última busca — F5"));
    connect(m_btn_reload, &QPushButton::clicked, this, &AbaPesquisa::pesquisar);

    m_btn_avancada = new QPushButton(tr("Avançada…"), this);
    m_btn_avancada->setObjectName("secondary");
    m_btn_avancada->setMinimumHeight(40);
    // F42 B5: variante de Find — busca estruturada por filtros.
    m_btn_avancada->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F));
    m_btn_avancada->setToolTip(tr("Abrir busca avançada com filtros estruturados — Ctrl+Shift+F"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_avancada);
    connect(m_btn_avancada, &QPushButton::clicked, this, [this]() {
        auto* dlg = new apresentacao::DialogoBuscaAvancada(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        connect(dlg, &apresentacao::DialogoBuscaAvancada::aplicar,
                this, &AbaPesquisa::pesquisarComCriterios);
        dlg->open();
    });

    layout->addWidget(m_campo_pesquisa);
    layout->addWidget(m_btn_buscar);
    layout->addWidget(m_btn_stop);
    layout->addWidget(m_btn_reload);
    layout->addWidget(m_btn_avancada);
    return layout;
}

QLayout* AbaPesquisa::criarChipsFiltro()
{
    auto* outer = new QVBoxLayout();
    outer->setSpacing(4);
    outer->setContentsMargins(0, 0, 0, 0);

    auto criarChip = [&](const QString& label, const QString& tip) -> QPushButton* {
        auto* btn = new QPushButton(label, this);
        btn->setObjectName("chip");
        btn->setCheckable(true);
        btn->setFixedHeight(28);
        btn->setToolTip(tip);
        apresentacao::animacoes::aplicarHoverAnim(btn);
        connect(btn, &QPushButton::toggled, this, &AbaPesquisa::aplicarFiltros);
        return btn;
    };

    // Linha 1 — mecânicas Pokémon
    auto* linhaPokemon = new QHBoxLayout();
    linhaPokemon->setSpacing(6);
    // Mecânicas TCG oficiais — TPCi mantém idênticas em todos os locales,
    // logo ficam fora de tr() (também blacklisted no hook i18n_enforce).
    m_filtro_ex     = criarChip("EX",            tr("Filtrar cartas com mecânica EX ou ex"));
    m_filtro_mega   = criarChip("Mega",          tr("Filtrar cartas Mega"));
    m_filtro_gx     = criarChip("GX",            tr("Filtrar cartas GX"));
    m_filtro_v      = criarChip("V / VMAX",      tr("Filtrar cartas V, VMAX e VSTAR"));
    m_filtro_single = criarChip("Single Prizer",
        tr("Single Prize — cartas sem mecânica especial de múltiplos prêmios"));
    linhaPokemon->addWidget(m_filtro_ex);
    linhaPokemon->addWidget(m_filtro_mega);
    linhaPokemon->addWidget(m_filtro_gx);
    linhaPokemon->addWidget(m_filtro_v);
    linhaPokemon->addWidget(m_filtro_single);
    linhaPokemon->addStretch();

    // Linha 2 — Trainer + Energia
    auto* linhaOutros = new QHBoxLayout();
    linhaOutros->setSpacing(6);
    m_filtro_item        = criarChip(tr("Item"),         tr("Filtrar cartas Item"));
    m_filtro_apoiador    = criarChip(tr("Apoiador"),     tr("Filtrar cartas Apoiador (Supporter)"));
    m_filtro_estadio     = criarChip(tr("Estádio"),      tr("Filtrar cartas Estádio (Stadium)"));
    m_filtro_equipamento = criarChip(tr("Equipamento"),  tr("Filtrar cartas Equipamento (Tool)"));
    m_filtro_acespec     = criarChip("ACE SPEC",         tr("Filtrar cartas com mecânica ACE SPEC"));
    m_filtro_energia_basica   = criarChip(tr("E. Básica"),   tr("Filtrar Energia Básica"));
    m_filtro_energia_especial = criarChip(tr("E. Especial"), tr("Filtrar Energia Especial"));
    linhaOutros->addWidget(m_filtro_item);
    linhaOutros->addWidget(m_filtro_apoiador);
    linhaOutros->addWidget(m_filtro_estadio);
    linhaOutros->addWidget(m_filtro_equipamento);
    linhaOutros->addWidget(m_filtro_acespec);
    linhaOutros->addWidget(m_filtro_energia_basica);
    linhaOutros->addWidget(m_filtro_energia_especial);
    linhaOutros->addStretch();

    outer->addLayout(linhaPokemon);
    outer->addLayout(linhaOutros);
    return outer;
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
    QWidget::setTabOrder(m_btn_reload,     m_btn_avancada);
    QWidget::setTabOrder(m_btn_avancada,   m_filtro_ex);
    QWidget::setTabOrder(m_filtro_ex,      m_filtro_mega);
    QWidget::setTabOrder(m_filtro_mega,    m_filtro_gx);
    QWidget::setTabOrder(m_filtro_gx,      m_filtro_v);
    QWidget::setTabOrder(m_filtro_v,              m_filtro_single);
    QWidget::setTabOrder(m_filtro_single,         m_filtro_item);
    QWidget::setTabOrder(m_filtro_item,           m_filtro_apoiador);
    QWidget::setTabOrder(m_filtro_apoiador,       m_filtro_estadio);
    QWidget::setTabOrder(m_filtro_estadio,        m_filtro_equipamento);
    QWidget::setTabOrder(m_filtro_equipamento,    m_filtro_acespec);
    QWidget::setTabOrder(m_filtro_acespec,        m_filtro_energia_basica);
    QWidget::setTabOrder(m_filtro_energia_basica, m_filtro_energia_especial);
}

void AbaPesquisa::aplicarFiltros()
{
    if (m_cartas_atuais.isEmpty()) return;

    m_criterios.subtipos_pokemon.clear();
    if (m_filtro_ex    ->isChecked()) m_criterios.subtipos_pokemon << "EX";
    if (m_filtro_mega  ->isChecked()) m_criterios.subtipos_pokemon << "Mega";
    if (m_filtro_gx    ->isChecked()) m_criterios.subtipos_pokemon << "GX";
    if (m_filtro_v     ->isChecked()) m_criterios.subtipos_pokemon << "V";
    if (m_filtro_single->isChecked()) m_criterios.subtipos_pokemon << "SinglePrize";

    m_criterios.subtipos_trainer.clear();
    if (m_filtro_item       ->isChecked()) m_criterios.subtipos_trainer << "Item";
    if (m_filtro_apoiador   ->isChecked()) m_criterios.subtipos_trainer << "Supporter";
    if (m_filtro_estadio    ->isChecked()) m_criterios.subtipos_trainer << "Stadium";
    if (m_filtro_equipamento->isChecked()) m_criterios.subtipos_trainer << "Tool";
    if (m_filtro_acespec    ->isChecked()) m_criterios.subtipos_trainer << "ACE SPEC";

    m_criterios.subtipos_energia.clear();
    if (m_filtro_energia_basica  ->isChecked()) m_criterios.subtipos_energia << "Basic";
    if (m_filtro_energia_especial->isChecked()) m_criterios.subtipos_energia << "Special";

    const auto filtradas = dominio::filtros_client::aplicar(m_cartas_atuais, m_criterios);
    m_grid->exibirCartas(filtradas);
    if (m_criterios.vazio()) {
        mostrarStatus(
            QString("%1 carta(s) encontrada(s)").arg(m_cartas_atuais.size()), false);
    } else {
        mostrarStatus(
            QString("%1 carta(s) filtrada(s)").arg(filtradas.size()), false);
    }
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

void AbaPesquisa::pesquisarComCriterios(const dominio::CriteriosBusca& criterios)
{
    m_lbl_status->hide();
    m_cartas_atuais.clear();
    m_grid->limpar();
    m_grid->mostrarCarregando(tr("Buscando..."));

    m_btn_buscar  ->setEnabled(false);
    m_btn_reload  ->setEnabled(false);
    m_btn_avancada->setEnabled(false);
    m_btn_stop    ->setEnabled(true);

    m_servico->consultarCartasComCriterios(criterios,
        [self = QPointer<AbaPesquisa>(this)]
        (QVector<dominio::CartaPokemon> cartas, QString erro) {
            if (!self) return;
            self->m_btn_buscar  ->setEnabled(true);
            self->m_btn_reload  ->setEnabled(true);
            self->m_btn_avancada->setEnabled(true);
            self->m_btn_stop    ->setEnabled(false);

            if (!erro.isEmpty()) {
                qWarning() << "AbaPesquisa: erro na busca avançada:" << erro;
                self->m_grid->esconderCarregando();
                self->mostrarStatus(tr("Erro: ") + erro, true);
                return;
            }
            if (cartas.isEmpty()) {
                self->m_grid->esconderCarregando();
                self->mostrarStatus(tr("Nenhuma carta encontrada."), false);
                return;
            }
            self->m_cartas_atuais = cartas;
            // Chips F34.1 continuam refinando o resultado avançado.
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
