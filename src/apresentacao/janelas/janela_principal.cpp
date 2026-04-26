#include "janela_principal.h"

#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"
#include "apresentacao/widgets/aba_pesquisa.h"
#include "apresentacao/widgets/aba_carta.h"
#include "apresentacao/widgets/tela_inicial.h"
#include "apresentacao/dialogos/dialogo_configuracoes.h"
#include "infraestrutura/cache/gerenciador_banco_dados.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"
#include "infraestrutura/seguranca/gerenciador_chaves.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/repositorios/repositorio_cartas_scrydex.h"
#include "infraestrutura/repositorios/repositorio_resultados_limitless.h"
#include "infraestrutura/repositorios/repositorio_decklists_limitless.h"
#include "infraestrutura/repositorios/repositorio_decks_sqlite.h"
#include "infraestrutura/repositorios/importador_limitless_http.h"
#include "servico/servico_consulta_cartas.h"
#include "servico/servico_resultados_competitivos.h"
#include "servico/servico_deckbuilder.h"
#include "servico/serializador_ptcgl.h"
#include "servico/servico_sinergia.h"
#include "apresentacao/widgets/aba_decks.h"
#include "apresentacao/widgets/aba_deckbuilder.h"
#include "apresentacao/widgets/aba_vgc.h"
#include "apresentacao/widgets/dialogo_ajuda.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkInformation>
#include <QProgressBar>
#include <QShortcut>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

#include "apresentacao/rotacao/notificador.h"
#include <QKeySequence>
#include <QStackedWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QIcon>
#include <QPixmap>
#include <QDebug>

namespace apresentacao {

JanelaPrincipal::JanelaPrincipal(QWidget* parent)
    : QMainWindow(parent)
{
    configurarServicos();
    configurarUI();
    configurarBarraTitulo();
}

JanelaPrincipal::~JanelaPrincipal() = default;

void JanelaPrincipal::configurarServicos()
{
    m_banco = std::make_unique<infraestrutura::GerenciadorBancoDados>();
    if (!m_banco->inicializar()) {
        qCritical() << "JanelaPrincipal: falha ao inicializar banco de dados";
        return;
    }

    m_cache              = std::make_unique<infraestrutura::GerenciadorCacheCartas>(m_banco->banco());
    m_gerenciador_chaves = std::make_unique<infraestrutura::GerenciadorChaves>(m_banco->banco());
    m_gerenciador_chaves->inicializar();
    m_cliente_http       = new infraestrutura::ClienteHttp(this);

    m_repositorio_cartas = std::make_shared<infraestrutura::RepositorioCartasScrydex>(
        *m_cliente_http, *m_cache);

    m_servico_cartas = std::make_shared<servico::ServicoConsultaCartas>(m_repositorio_cartas);

    // Usa API (com chave) se configurada; caso contrário, scraping público (F27)
    std::shared_ptr<dominio::IRepositorioResultados> rep_limitless;
    if (!m_gerenciador_chaves->recuperarChave("limitless").isEmpty()) {
        qDebug() << "JanelaPrincipal: Limitless via API (chave configurada)";
        rep_limitless = std::make_shared<infraestrutura::RepositorioResultadosLimitless>(
            *m_cliente_http, *m_cache, *m_gerenciador_chaves);
    } else {
        qDebug() << "JanelaPrincipal: Limitless via scraping (sem chave de API)";
        rep_limitless = std::make_shared<infraestrutura::RepositorioDecklistsLimitless>(
            *m_cliente_http, *m_cache);
    }
    m_servico_resultados = std::make_shared<servico::ServicoResultadosCompetitivos>(rep_limitless);
    m_servico_sinergia   = std::make_shared<servico::ServicoSinergia>(rep_limitless, m_servico_cartas);

    // Deckbuilder (F25) — migrar cria tabelas se ainda não existirem.
    // Chamamos migrar() no tipo concreto (não está na interface) e depois
    // fazemos upcast implícito para IRepositorioDecks.
    auto repo_concreto = std::make_shared<infraestrutura::RepositorioDecksSqlite>(m_banco->banco());
    repo_concreto->migrar();
    m_repo_decks = repo_concreto;
    m_servico_deckbuilder  = std::make_shared<servico::ServicoDeckbuilder>();
    m_serializador_ptcgl   = std::make_shared<servico::SerializadorPtcgl>();
    m_importador_limitless = std::make_shared<infraestrutura::ImportadorLimitlessHttp>(
        *m_cliente_http, *m_repositorio_cartas);
}

QTabWidget* JanelaPrincipal::criarWidgetAbas(QStackedWidget* stack)
{
    auto* tab = new QTabWidget(stack);
    tab->setTabsClosable(true);
    tab->setMovable(true);
    connect(tab, &QTabWidget::tabCloseRequested, this, &JanelaPrincipal::fecharAba);

    m_btn_nova_aba = new QToolButton();
    m_btn_nova_aba->setObjectName("novaAba");
    m_btn_nova_aba->setText("+");
    m_btn_nova_aba->setFixedSize(34, 34);
    connect(m_btn_nova_aba, &QToolButton::clicked, this, &JanelaPrincipal::abrirNovaAbaInicial);

    auto* cornerWrapper = new QWidget(tab);
    auto* cornerLayout  = new QHBoxLayout(cornerWrapper);
    cornerLayout->setContentsMargins(4, 0, 8, 0);
    cornerLayout->addWidget(m_btn_nova_aba);
    tab->setCornerWidget(cornerWrapper, Qt::TopRightCorner);
    return tab;
}

void JanelaPrincipal::configurarUI()
{
    setWindowTitle("PokemonTCGViewer");
    resize(1300, 900);

    auto* centralWidget = new QWidget(this);
    auto* layoutCentral = new QVBoxLayout(centralWidget);
    layoutCentral->setContentsMargins(0, 0, 0, 0);
    layoutCentral->setSpacing(0);

    m_barra_titulo = new QWidget(centralWidget);
    m_barra_titulo->setFixedHeight(48);

    auto* separador = new QFrame(centralWidget);
    separador->setObjectName("separador");
    separador->setFixedHeight(1);
    separador->setFrameShape(QFrame::NoFrame);

    m_stack = new QStackedWidget(centralWidget);

    auto* splash = new TelaInicial(m_stack);
    m_tela_inicial = splash;
    connect(splash, &TelaInicial::pesquisarSolicitado,
            this, &JanelaPrincipal::abrirAbaPesquisa);
    connect(splash, &TelaInicial::abrirDeckbuilder, this, [this]() {
        mostrarAbas();
        m_tab_widget->setCurrentWidget(m_aba_decks);
    });
    m_stack->addWidget(splash);                  // index 0

    m_tab_widget = criarWidgetAbas(m_stack);
    m_stack->addWidget(m_tab_widget);            // index 1
    m_stack->setCurrentIndex(0);

    // Aba "Decks" permanente (F25 + F25.2)
    m_aba_decks = new apresentacao::AbaDecks(
        m_repo_decks, m_serializador_ptcgl, m_importador_limitless, this);
    m_tab_widget->addTab(m_aba_decks, "Decks");

    // Modo "VGC" como pilar paralelo do app (F35) — não é aba, é uma página inteira
    // do QStackedWidget acessada via toggle "🃏 TCG / 🎮 VGC" no header.
    m_aba_vgc = new apresentacao::AbaVgc(this);
    m_stack->addWidget(m_aba_vgc);  // index 2

    connect(m_aba_decks, &apresentacao::AbaDecks::abrirDeck, this,
            [this](const QString& deck_id) {
        // Já existe aba aberta para este deck? foca em vez de duplicar
        for (int i = 0; i < m_tab_widget->count(); ++i) {
            if (auto* aba = qobject_cast<apresentacao::AbaDeckbuilder*>(m_tab_widget->widget(i));
                aba && aba->deckId() == deck_id) {
                m_tab_widget->setCurrentIndex(i);
                mostrarAbas();
                return;
            }
        }

        auto* aba = new apresentacao::AbaDeckbuilder(
            deck_id, m_repo_decks, m_servico_deckbuilder, m_repositorio_cartas,
            m_serializador_ptcgl, m_servico_cartas, m_servico_sinergia,
            *m_cliente_http, *m_cache);
        const QString titulo_inicial = aba->nomeDeck().isEmpty()
            ? QStringLiteral("Deck") : aba->nomeDeck();
        const int idx = m_tab_widget->addTab(aba, titulo_inicial);
        m_tab_widget->setTabsClosable(true);
        m_tab_widget->setCurrentIndex(idx);
        // Atualiza o label da aba quando o usuário renomeia o deck inline
        connect(aba, &apresentacao::AbaDeckbuilder::nomeAlterado, this,
                [this, aba](const QString& novo) {
            const int i = m_tab_widget->indexOf(aba);
            if (i >= 0) m_tab_widget->setTabText(i,
                novo.isEmpty() ? QStringLiteral("Deck") : novo);
        });
        // Fecha a aba e atualiza a lista de decks após delete
        connect(aba, &apresentacao::AbaDeckbuilder::deckDeletado, this,
                [this, aba](const QString&) {
            const int i = m_tab_widget->indexOf(aba);
            if (i >= 0) {
                m_tab_widget->removeTab(i);
                aba->deleteLater();
            }
        });
        mostrarAbas();
    });

    layoutCentral->addWidget(m_barra_titulo);
    layoutCentral->addWidget(separador);
    layoutCentral->addWidget(m_stack, 1);
    setCentralWidget(centralWidget);

    configurarMenuBar();
    configurarToolBar();
    configurarStatusBar();
}

void JanelaPrincipal::configurarStatusBar()
{
    auto* sb = statusBar();
    sb->setSizeGripEnabled(true);

    // Fatia 1: mensagem transiente (à esquerda — usa showMessage())
    sb->showMessage(tr("Pronto."), 3000);

    // Fatia 2: tema atual
    m_status_tema = new QLabel(this);
    m_status_tema->setObjectName("statusTema");
    sb->addPermanentWidget(m_status_tema);

    // Fatia 3: janela Standard (rotação) — F37
    m_status_rotacao = new QLabel(this);
    m_status_rotacao->setObjectName("statusRotacao");
    sb->addPermanentWidget(m_status_rotacao);

    // Fatia 4: status de rede (online/offline via QNetworkInformation)
    m_status_rede = new QLabel(this);
    m_status_rede->setObjectName("statusRede");
    if (QNetworkInformation::loadBackendByFeatures(QNetworkInformation::Feature::Reachability)) {
        auto* info = QNetworkInformation::instance();
        auto atualizarRede = [this, info]() {
            const bool online = info->reachability() == QNetworkInformation::Reachability::Online;
            m_status_rede->setText(online ? tr("🌐 Online") : tr("⚠ Offline"));
            m_status_rede->setStyleSheet(QString("color: %1;")
                .arg(online ? tema::positivo() : tema::negativo()));
        };
        atualizarRede();
        connect(info, &QNetworkInformation::reachabilityChanged, this, atualizarRede);
    } else {
        m_status_rede->setText(tr("🌐 —"));
    }
    sb->addPermanentWidget(m_status_rede);

    // Fatia 5: barra de progresso (oculta por default — visível durante operações)
    m_status_progresso = new QProgressBar(this);
    m_status_progresso->setMaximumWidth(140);
    m_status_progresso->setMaximumHeight(14);
    m_status_progresso->setTextVisible(false);
    m_status_progresso->setRange(0, 100);
    m_status_progresso->setValue(0);
    m_status_progresso->hide();
    sb->addPermanentWidget(m_status_progresso);

    atualizarStatusTema();
    atualizarStatusRotacao();

    // Sincronização viva
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { atualizarStatusTema(); });
    connect(&apresentacao::rotacao::Notificador::instancia(),
            &apresentacao::rotacao::Notificador::janelaMudou,
            this, [this](const QStringList&) { atualizarStatusRotacao(); });
}

void JanelaPrincipal::atualizarStatusTema()
{
    using M = tema::ModoTema;
    QString rotulo;
    switch (tema::modoAtual()) {
        case M::Claro:  rotulo = tr("☀ Claro");  break;
        case M::Escuro: rotulo = tr("🌙 Escuro"); break;
        case M::Auto:   rotulo = tr("🌓 Auto");   break;
    }
    m_status_tema->setText(tr("Tema: %1").arg(rotulo));
}

void JanelaPrincipal::atualizarStatusRotacao()
{
    const auto janela = apresentacao::rotacao::janelaAtualDoSettings();
    if (janela.isEmpty()) {
        m_status_rotacao->setText(tr("Standard: —"));
    } else {
        m_status_rotacao->setText(tr("Standard: %1").arg(janela.join(QStringLiteral(", "))));
    }
}

void JanelaPrincipal::configurarMenuBar()
{
    auto* menu_bar = menuBar();

    // QActions compartilhadas (membros) — usadas por menu bar e toolbar.
    m_act_nova_aba = new QAction(tr("&Nova aba"), this);
    m_act_nova_aba->setShortcut(QKeySequence::AddTab);  // Ctrl+T
    m_act_nova_aba->setIcon(style()->standardIcon(QStyle::SP_FileDialogNewFolder));
    connect(m_act_nova_aba, &QAction::triggered, this, &JanelaPrincipal::abrirNovaAbaInicial);

    m_act_fechar_aba = new QAction(tr("&Fechar aba"), this);
    m_act_fechar_aba->setShortcut(QKeySequence::Close);  // Ctrl+W
    m_act_fechar_aba->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
    connect(m_act_fechar_aba, &QAction::triggered, this, &JanelaPrincipal::fecharAbaAtiva);

    m_act_configuracoes = new QAction(tr("&Configurações…"), this);
    m_act_configuracoes->setShortcut(QKeySequence::Preferences);
    m_act_configuracoes->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    m_act_configuracoes->setMenuRole(QAction::PreferencesRole);
    connect(m_act_configuracoes, &QAction::triggered, this, &JanelaPrincipal::abrirConfiguracoes);

    m_act_ajuda = new QAction(tr("&Conteúdo (Ajuda)"), this);
    m_act_ajuda->setShortcut(QKeySequence::HelpContents);  // F1
    m_act_ajuda->setIcon(style()->standardIcon(QStyle::SP_DialogHelpButton));
    connect(m_act_ajuda, &QAction::triggered, this, &JanelaPrincipal::abrirAjuda);

    m_act_pesquisar = new QAction(tr("Nova &Pesquisa"), this);
    m_act_pesquisar->setShortcut(QKeySequence::Find);  // Ctrl+F
    m_act_pesquisar->setIcon(style()->standardIcon(QStyle::SP_FileDialogContentsView));
    connect(m_act_pesquisar, &QAction::triggered, this, [this]() {
        abrirAbaPesquisa(QString());
    });

    m_act_decks = new QAction(tr("Ir para &Decks"), this);
    m_act_decks->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    m_act_decks->setIcon(style()->standardIcon(QStyle::SP_DirIcon));
    connect(m_act_decks, &QAction::triggered, this, [this]() {
        if (m_aba_decks) {
            mostrarAbas();
            m_tab_widget->setCurrentWidget(m_aba_decks);
        }
    });

    m_act_tema_cicla = new QAction(tr("Alternar tema"), this);
    m_act_tema_cicla->setIcon(style()->standardIcon(QStyle::SP_DesktopIcon));
    connect(m_act_tema_cicla, &QAction::triggered, this, &JanelaPrincipal::ciclarTema);

    // Arquivo
    auto* m_arquivo = menu_bar->addMenu(tr("&Arquivo"));
    m_arquivo->addAction(m_act_nova_aba);
    m_arquivo->addAction(m_act_fechar_aba);
    m_arquivo->addSeparator();
    m_arquivo->addAction(m_act_pesquisar);
    m_arquivo->addAction(m_act_configuracoes);
    m_arquivo->addSeparator();

    auto* a_sair = m_arquivo->addAction(tr("Sai&r"));
    a_sair->setShortcut(QKeySequence::Quit);  // Ctrl+Q
    a_sair->setMenuRole(QAction::QuitRole);
    connect(a_sair, &QAction::triggered, this, &QWidget::close);

    // Ver
    auto* m_ver = menu_bar->addMenu(tr("&Ver"));
    auto* a_tela_cheia = m_ver->addAction(tr("&Tela cheia"));
    a_tela_cheia->setShortcut(QKeySequence::FullScreen);  // F11
    a_tela_cheia->setCheckable(true);
    connect(a_tela_cheia, &QAction::triggered, this, &JanelaPrincipal::alternarTelaCheia);

    auto* m_tema = m_ver->addMenu(tr("Te&ma"));
    auto* a_tema_claro  = m_tema->addAction(tr("&Claro"));
    auto* a_tema_escuro = m_tema->addAction(tr("&Escuro"));
    auto* a_tema_auto   = m_tema->addAction(tr("&Automático"));
    a_tema_claro->setCheckable(true);
    a_tema_escuro->setCheckable(true);
    a_tema_auto->setCheckable(true);
    auto* grupo_tema = new QActionGroup(this);
    grupo_tema->addAction(a_tema_claro);
    grupo_tema->addAction(a_tema_escuro);
    grupo_tema->addAction(a_tema_auto);
    grupo_tema->setExclusive(true);
    auto sincronizarTemaActions = [a_tema_claro, a_tema_escuro, a_tema_auto]() {
        using M = tema::ModoTema;
        switch (tema::modoAtual()) {
            case M::Claro:  a_tema_claro->setChecked(true);  break;
            case M::Escuro: a_tema_escuro->setChecked(true); break;
            case M::Auto:   a_tema_auto->setChecked(true);   break;
        }
    };
    sincronizarTemaActions();
    connect(a_tema_claro,  &QAction::triggered, this, []() { tema::definirModo(tema::ModoTema::Claro); });
    connect(a_tema_escuro, &QAction::triggered, this, []() { tema::definirModo(tema::ModoTema::Escuro); });
    connect(a_tema_auto,   &QAction::triggered, this, []() { tema::definirModo(tema::ModoTema::Auto); });
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [sincronizarTemaActions](tema::ModoTema) { sincronizarTemaActions(); });

    // Modo (TCG/VGC)
    m_act_modo_tcg = new QAction(tr("Pokémon &TCG"), this);
    m_act_modo_tcg->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_1));
    m_act_modo_tcg->setCheckable(true);
    m_act_modo_tcg->setChecked(true);
    m_act_modo_vgc = new QAction(tr("Pokémon &VGC"), this);
    m_act_modo_vgc->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_2));
    m_act_modo_vgc->setCheckable(true);
    auto* grupo_modo_action = new QActionGroup(this);
    grupo_modo_action->addAction(m_act_modo_tcg);
    grupo_modo_action->addAction(m_act_modo_vgc);
    grupo_modo_action->setExclusive(true);
    connect(m_act_modo_tcg, &QAction::triggered, this, [this]() {
        m_stack->setCurrentIndex(m_ultimo_idx_tcg);
        if (m_btn_modo_tcg) m_btn_modo_tcg->setChecked(true);
    });
    connect(m_act_modo_vgc, &QAction::triggered, this, &JanelaPrincipal::mostrarModoVgc);

    auto* m_modo = menu_bar->addMenu(tr("&Modo"));
    m_modo->addAction(m_act_modo_tcg);
    m_modo->addAction(m_act_modo_vgc);

    // Ajuda
    auto* m_ajuda = menu_bar->addMenu(tr("A&juda"));
    m_ajuda->addAction(m_act_ajuda);
}

void JanelaPrincipal::configurarToolBar()
{
    auto* tb = addToolBar(tr("Principal"));
    tb->setObjectName("toolbarPrincipal");
    tb->setMovable(true);
    tb->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    tb->addAction(m_act_pesquisar);
    tb->addAction(m_act_decks);
    tb->addSeparator();
    tb->addAction(m_act_modo_tcg);
    tb->addAction(m_act_modo_vgc);
    tb->addSeparator();
    tb->addAction(m_act_nova_aba);
    tb->addAction(m_act_fechar_aba);
    tb->addSeparator();

    auto* spacer = new QWidget(tb);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);

    tb->addAction(m_act_tema_cicla);
    tb->addAction(m_act_configuracoes);
    tb->addAction(m_act_ajuda);
}

void JanelaPrincipal::fecharAbaAtiva()
{
    if (!m_tab_widget) return;
    const int idx = m_tab_widget->currentIndex();
    if (idx < 0) return;
    if (m_tab_widget->widget(idx) == m_aba_decks) return;  // permanente
    fecharAba(idx);
}

void JanelaPrincipal::alternarTelaCheia()
{
    if (isFullScreen()) showNormal();
    else showFullScreen();
}

void JanelaPrincipal::abrirNovaAbaInicial()
{
    auto* tela = new TelaInicial(m_tab_widget);
    int idx = m_tab_widget->addTab(tela, "Nova aba");
    m_tab_widget->setCurrentIndex(idx);
    mostrarAbas();

    connect(tela, &TelaInicial::abrirDeckbuilder, this, [this, tela]() {
        const int i = m_tab_widget->indexOf(tela);
        m_tab_widget->removeTab(i);
        tela->deleteLater();
        m_tab_widget->setCurrentWidget(m_aba_decks);
    });
    connect(tela, &TelaInicial::pesquisarSolicitado,
            this, [this, tela](const QString& consulta) {
        const int i = m_tab_widget->indexOf(tela);

        auto* aba = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
        connect(aba, &AbaPesquisa::cartaSelecionada,
                this, &JanelaPrincipal::abrirAbaCarta);

        m_tab_widget->insertTab(i, aba, consulta);
        m_tab_widget->setCurrentIndex(i);
        m_tab_widget->removeTab(m_tab_widget->indexOf(tela));
        tela->deleteLater();

        aba->pesquisarExterno(consulta);
    });
}

void JanelaPrincipal::abrirAbaPesquisa(const QString& consulta)
{
    auto* aba = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
    connect(aba, &AbaPesquisa::cartaSelecionada,
            this, &JanelaPrincipal::abrirAbaCarta);
    const QString titulo = consulta.isEmpty() ? "Pesquisa" : consulta;
    m_tab_widget->addTab(aba, titulo);
    m_tab_widget->setCurrentWidget(aba);
    mostrarAbas();

    if (!consulta.isEmpty())
        aba->pesquisarExterno(consulta);
}

void JanelaPrincipal::mostrarTelaInicial()
{
    m_stack->setCurrentIndex(0);
    if (m_btn_modo_tcg) m_btn_modo_tcg->setChecked(true);
}

void JanelaPrincipal::mostrarAbas()
{
    m_stack->setCurrentIndex(1);
    if (m_btn_modo_tcg) m_btn_modo_tcg->setChecked(true);
}

void JanelaPrincipal::mostrarModoVgc()
{
    // F35: memoriza onde o usuário estava no TCG (splash idx=0 ou abas idx=1)
    // para que ao voltar de VGC ele recupere a mesma vista.
    const int idx_atual = m_stack->currentIndex();
    if (idx_atual != 2) m_ultimo_idx_tcg = idx_atual;
    m_stack->setCurrentIndex(2);
    if (m_btn_modo_vgc) m_btn_modo_vgc->setChecked(true);
}

void JanelaPrincipal::configurarBarraTitulo()
{
    auto* layout = new QHBoxLayout(m_barra_titulo);
    layout->setContentsMargins(12, 0, 12, 0);
    layout->setSpacing(8);

    // Ícone placeholder (cor de branding — não muda com o tema)
    auto* lblIcone = new QLabel(this);
    lblIcone->setFixedSize(28, 28);
    lblIcone->setStyleSheet(
        QString("background: %1; border-radius: 4px; color: %2; font-weight: bold;")
            .arg(tema::negativo(), tema::branco()));
    lblIcone->setAlignment(Qt::AlignCenter);
    lblIcone->setText("P");

    auto* lblTitulo = new QLabel("PokemonTCGViewer", this);

    // F35: toggle de modo do app — TCG (cartas físicas) vs VGC (videogame).
    // Funcionam como pilares paralelos; o usuário alterna entre dois "mundos".
    m_btn_modo_tcg = new QToolButton(this);
    m_btn_modo_tcg->setObjectName("modoApp");
    m_btn_modo_tcg->setText(QStringLiteral("🃏 Pokémon TCG"));
    m_btn_modo_tcg->setCheckable(true);
    m_btn_modo_tcg->setChecked(true);
    m_btn_modo_tcg->setToolTip(QStringLiteral("Modo TCG — cartas físicas (Pesquisa, Decks, etc.)"));
    connect(m_btn_modo_tcg, &QToolButton::clicked, this, [this]() {
        // F35: volta para o último idx TCG (splash ou abas) — preserva o que o usuário estava vendo.
        m_stack->setCurrentIndex(m_ultimo_idx_tcg);
        m_btn_modo_tcg->setChecked(true);
    });

    m_btn_modo_vgc = new QToolButton(this);
    m_btn_modo_vgc->setObjectName("modoApp");
    m_btn_modo_vgc->setText(QStringLiteral("🎮 Pokémon VGC"));
    m_btn_modo_vgc->setCheckable(true);
    m_btn_modo_vgc->setToolTip(QStringLiteral("Modo VGC — videogame competitivo (em construção)"));
    connect(m_btn_modo_vgc, &QToolButton::clicked, this, &JanelaPrincipal::mostrarModoVgc);

    auto* grupo_modo = new QButtonGroup(this);
    grupo_modo->setExclusive(true);
    grupo_modo->addButton(m_btn_modo_tcg);
    grupo_modo->addButton(m_btn_modo_vgc);

    m_btn_tema = new QToolButton(this);
    m_btn_tema->setObjectName("themeBtn");
    m_btn_tema->setIconSize(QSize(24, 24));
    m_btn_tema->setFixedSize(36, 36);
    atualizarBotaoTema();
    connect(m_btn_tema, &QToolButton::clicked, this, &JanelaPrincipal::ciclarTema);
    // F32: ouvir mudanças vindas do DialogoConfiguracoes para manter o ícone sincronizado.
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { atualizarBotaoTema(); });

    m_btn_configuracoes = new QPushButton("Configurações", this);
    connect(m_btn_configuracoes, &QPushButton::clicked,
            this, &JanelaPrincipal::abrirConfiguracoes);

    m_btn_ajuda = new QPushButton(QStringLiteral("Ajuda"), this);
    m_btn_ajuda->setToolTip(QStringLiteral("Ajuda — atalho F1"));
    connect(m_btn_ajuda, &QPushButton::clicked, this, &JanelaPrincipal::abrirAjuda);

    auto* atalho_f1 = new QShortcut(QKeySequence(Qt::Key_F1), this);
    atalho_f1->setContext(Qt::ApplicationShortcut);
    connect(atalho_f1, &QShortcut::activated, this, &JanelaPrincipal::abrirAjuda);

    layout->addWidget(lblIcone);
    layout->addWidget(lblTitulo);
    layout->addSpacing(20);
    layout->addWidget(m_btn_modo_tcg);
    layout->addWidget(m_btn_modo_vgc);
    layout->addStretch();
    layout->addWidget(m_btn_tema);
    layout->addWidget(m_btn_ajuda);
    layout->addWidget(m_btn_configuracoes);
}

void JanelaPrincipal::ciclarTema()
{
    using M = tema::ModoTema;
    switch (tema::modoAtual()) {
        case M::Auto:   tema::definirModo(M::Claro);  break;
        case M::Claro:  tema::definirModo(M::Escuro); break;
        case M::Escuro: tema::definirModo(M::Auto);   break;
    }
    atualizarBotaoTema();
}

void JanelaPrincipal::atualizarBotaoTema()
{
    using M = tema::ModoTema;
    struct { const char* path; const char* tip; } info;
    switch (tema::modoAtual()) {
        case M::Auto:   info = { ":/tema/os_dois.png", "Tema: Auto → Claro"   }; break;
        case M::Claro:  info = { ":/tema/sun.png",     "Tema: Claro → Escuro" }; break;
        case M::Escuro: info = { ":/tema/moon.png",    "Tema: Escuro → Auto"  }; break;
    }
    m_btn_tema->setIcon(QIcon(info.path));
    m_btn_tema->setText({});
    m_btn_tema->setToolTip(info.tip);
}

void JanelaPrincipal::abrirAbaCarta(const dominio::CartaPokemon& carta)
{
    for (int i = 0; i < m_tab_widget->count(); ++i) {
        if (auto* aba = qobject_cast<AbaCarta*>(m_tab_widget->widget(i))) {
            if (aba->idCarta() == carta.id) {
                m_tab_widget->setCurrentIndex(i);
                return;
            }
        }
    }

    auto* aba = new AbaCarta(carta, m_servico_cartas, m_servico_resultados,
                             *m_cliente_http, *m_cache,
                             m_repo_decks, m_servico_deckbuilder, this);
    const QString num    = carta.numero_impresso.isEmpty() ? carta.numero : carta.numero_impresso;
    const QString total  = carta.total_colecao > 0 ? QString::number(carta.total_colecao) : "?";
    const QString titulo = num.isEmpty()
        ? carta.nome
        : QString("%1 %2/%3").arg(carta.nome, num, total);

    m_tab_widget->addTab(aba, titulo);
    m_tab_widget->setCurrentWidget(aba);
}

void JanelaPrincipal::fecharAba(int index)
{
    if (m_tab_widget->widget(index) == m_aba_decks) return;

    QWidget* w = m_tab_widget->widget(index);
    m_tab_widget->removeTab(index);
    w->deleteLater();

    if (m_tab_widget->count() == 0)
        mostrarTelaInicial();
}

void JanelaPrincipal::abrirConfiguracoes()
{
    DialogoConfiguracoes dlg(*m_gerenciador_chaves, this);
    dlg.exec();
}

void JanelaPrincipal::abrirAjuda()
{
    // Não-modal — usuário pode consultar regras enquanto interage com a app.
    // Reutiliza o dialog se já está aberto (evita múltiplas janelas).
    if (m_dialogo_ajuda) {
        m_dialogo_ajuda->show();
        m_dialogo_ajuda->raise();
        m_dialogo_ajuda->activateWindow();
        return;
    }
    m_dialogo_ajuda = new DialogoAjuda(this);
    m_dialogo_ajuda->setAttribute(Qt::WA_DeleteOnClose);
    m_dialogo_ajuda->show();
}

} // namespace apresentacao
