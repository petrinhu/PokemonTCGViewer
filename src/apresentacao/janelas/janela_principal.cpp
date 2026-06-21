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
#include "apresentacao/widgets/dialogo_escolher_deck.h"
#include "apresentacao/widgets/dialogo_resultado_validacao.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkInformation>
#include <QProgressBar>
#include <QDesktopServices>
#include <QFont>
#include <QMessageBox>
#include <QPainter>
#include <QTextBrowser>
#include <QUrl>
#include <QPixmap>
#include <QShortcut>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

#include "apresentacao/rotacao/notificador.h"
#include "apresentacao/animacoes/animacao_hover.h"
#include "apresentacao/animacoes/fade_widget.h"
#include "apresentacao/animacoes/menu_animavel.h"
#include "apresentacao/configuracoes/idioma.h"
#include "apresentacao/configuracoes/chaves_settings.h"
#include "apresentacao/dialogos/dialogo_aviso_traducao.h"
#include "apresentacao/dialogos/dialogo_restart_idioma.h"

#include <QCursor>
#include <QProcess>
#include <QSettings>
#include <QTimer>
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

    // F31 (warning γ — 1-shot): no 1º boot do app em locale ≠ pt-br,
    // mostrar dialog explicando que tradução é automática + canais
    // de contato. Marcado como "visto" por locale em QSettings.
    {
        const QString locale = apresentacao::idioma::resolvidoDoSettings();
        if (locale != QStringLiteral("pt_BR")) {
            const QString flag =
                QStringLiteral("Aviso/traducao_visto_") + locale;
            QSettings s;
            if (!s.value(flag, false).toBool()) {
                QTimer::singleShot(0, this, [this, locale, flag]() {
                    DialogoAvisoTraducao dlg(
                        apresentacao::idioma::nomeAmigavel(locale), this);
                    dlg.exec();
                    QSettings().setValue(flag, true);
                });
            }
        }
    }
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

QTabWidget* JanelaPrincipal::criarWidgetAbas(QStackedWidget*)
{
    // F39 fase 4 (revisão): navegação por páginas — função vestigial.
    return nullptr;
}

void JanelaPrincipal::configurarUI()
{
    setWindowTitle("PokemonTCGViewer");
    resize(1300, 900);

    // F39 fase 4 (revisão): navegação por páginas no QStackedWidget — sem QTabWidget.
    // TelaInicial (Pikachu + busca + Deckbuilder) é o boot. AbaDecks e AbaVgc são
    // páginas permanentes acessadas via toolbar. AbaPesquisa, AbaCarta e
    // AbaDeckbuilder são páginas dinâmicas — recriadas conforme uso (substituem
    // a anterior do mesmo tipo, sem múltiplas instâncias simultâneas).
    m_stack = new QStackedWidget(this);

    auto* splash = new TelaInicial(m_stack);
    m_tela_inicial = splash;
    m_stack->addWidget(splash);

    m_aba_decks = new apresentacao::AbaDecks(
        m_repo_decks, m_serializador_ptcgl, m_importador_limitless, this);
    m_stack->addWidget(m_aba_decks);

    m_aba_vgc = new apresentacao::AbaVgc(this);
    m_stack->addWidget(m_aba_vgc);

    m_stack->setCurrentWidget(splash);

    // Wiring de navegação:
    connect(splash, &TelaInicial::pesquisarSolicitado,
            this, &JanelaPrincipal::abrirAbaPesquisa);
    connect(splash, &TelaInicial::buscarComCriteriosSolicitado,
            this, &JanelaPrincipal::abrirAbaPesquisaComCriterios);
    connect(m_aba_decks, &apresentacao::AbaDecks::abrirDeck,
            this, &JanelaPrincipal::abrirDeckPorId);

    setCentralWidget(m_stack);

    configurarMenuBar();
    configurarToolBar();
    configurarStatusBar();
}

void JanelaPrincipal::abrirDeckPorId(const QString& deck_id)
{
    if (m_aba_deckbuilder) {
        if (m_aba_deckbuilder->deckId() == deck_id) {
            m_stack->setCurrentWidget(m_aba_deckbuilder);
            return;
        }
        m_stack->removeWidget(m_aba_deckbuilder);
        m_aba_deckbuilder->deleteLater();
        m_aba_deckbuilder = nullptr;
    }

    m_aba_deckbuilder = new apresentacao::AbaDeckbuilder(
        deck_id, m_repo_decks, m_servico_deckbuilder, m_repositorio_cartas,
        m_serializador_ptcgl, m_servico_cartas, m_servico_sinergia,
        *m_cliente_http, *m_cache);
    m_stack->addWidget(m_aba_deckbuilder);
    m_stack->setCurrentWidget(m_aba_deckbuilder);

    connect(m_aba_deckbuilder, &apresentacao::AbaDeckbuilder::deckDeletado,
            this, [this](const QString&) {
        if (!m_aba_deckbuilder) return;
        m_stack->removeWidget(m_aba_deckbuilder);
        m_aba_deckbuilder->deleteLater();
        m_aba_deckbuilder = nullptr;
        m_stack->setCurrentWidget(m_aba_decks);
    });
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

    // F31 (warning γ): badge persistente quando locale ≠ pt_BR.
    // Some quando o .ts do locale tem <extra-human-reviewed>true</extra>.
    // (Por enquanto, sem revisão humana prevista — sempre aparece em
    //  qualquer locale ≠ pt_BR.)
    {
        const QString locale = apresentacao::idioma::resolvidoDoSettings();
        if (locale != QStringLiteral("pt_BR")) {
            auto* badge = new QLabel(QStringLiteral("⚠ ") + tr("Tradução automática"), this);
            badge->setObjectName("statusTraducaoAutomatica");
            badge->setStyleSheet(QStringLiteral("color: %1; padding: 0 6px;")
                                     .arg(tema::avisoTexto()));
            badge->setToolTip(tr(
                "Esta tradução foi gerada por IA. Reporte erros via Sobre…"));
            sb->addPermanentWidget(badge);
        }
    }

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
    m_act_configuracoes = new QAction(tr("&Configurações…"), this);
    m_act_configuracoes->setShortcut(QKeySequence::Preferences);
    m_act_configuracoes->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    m_act_configuracoes->setMenuRole(QAction::PreferencesRole);
    connect(m_act_configuracoes, &QAction::triggered, this, &JanelaPrincipal::abrirConfiguracoes);

    m_act_ajuda = new QAction(tr("&Conteúdo (Ajuda)"), this);
    m_act_ajuda->setShortcut(QKeySequence::HelpContents);  // F1
    m_act_ajuda->setIcon(style()->standardIcon(QStyle::SP_DialogHelpButton));
    connect(m_act_ajuda, &QAction::triggered, this, &JanelaPrincipal::abrirAjuda);

    // TCG actions
    auto iconeEmoji = [](const QString& emoji) {
        const int tam = 32;
        QPixmap pix(tam, tam);
        pix.fill(Qt::transparent);
        QPainter p(&pix);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);
        QFont f = p.font();
        f.setPixelSize(static_cast<int>(tam * 0.78));
        p.setFont(f);
        p.drawText(pix.rect(), Qt::AlignCenter, emoji);
        p.end();
        return QIcon(pix);
    };

    m_act_busca = new QAction(tr("Busca"), this);
    m_act_busca->setShortcut(QKeySequence::Find);  // Ctrl+F
    m_act_busca->setIcon(iconeEmoji(QStringLiteral("🔍")));
    m_act_busca->setToolTip(tr("Buscar Cartas — Ctrl+F"));
    connect(m_act_busca, &QAction::triggered, this, &JanelaPrincipal::mostrarTelaInicial);

    m_act_decks = new QAction(tr("Decks"), this);
    m_act_decks->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    m_act_decks->setIcon(iconeEmoji(QStringLiteral("🗂")));
    m_act_decks->setToolTip(tr("Lista dos seus decks — Ctrl+D"));
    connect(m_act_decks, &QAction::triggered, this, &JanelaPrincipal::mostrarDecks);

    m_act_deckbuilder = new QAction(tr("Deckbuilder"), this);
    m_act_deckbuilder->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
    m_act_deckbuilder->setIcon(iconeEmoji(QStringLiteral("✏️")));
    m_act_deckbuilder->setToolTip(tr("Deckbuilder do deck atual — Ctrl+B"));
    connect(m_act_deckbuilder, &QAction::triggered, this,
            &JanelaPrincipal::abrirDeckbuilderEscolhendoSeNecessario);

    m_act_importar_deck = new QAction(tr("Importar deck…"), this);
    m_act_importar_deck->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_I));
    m_act_importar_deck->setIcon(iconeEmoji(QStringLiteral("📥")));
    m_act_importar_deck->setToolTip(tr("Importar deck (PTCGL ou URL Limitless) — Ctrl+I"));
    connect(m_act_importar_deck, &QAction::triggered, this, [this]() {
        mostrarDecks();
        if (m_aba_decks) m_aba_decks->solicitarImportacao();
    });

    m_act_exportar_deck = new QAction(tr("Exportar deck (PDF)…"), this);
    m_act_exportar_deck->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
    m_act_exportar_deck->setIcon(iconeEmoji(QStringLiteral("📄")));
    m_act_exportar_deck->setToolTip(tr("Salvar PDF do deck atual (ou escolher um) — Ctrl+E"));
    connect(m_act_exportar_deck, &QAction::triggered, this,
            &JanelaPrincipal::exportarDeckAtualOuEscolher);

    m_act_validar_deck = new QAction(tr("Validar deck…"), this);
    m_act_validar_deck->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V));
    m_act_validar_deck->setIcon(iconeEmoji(QStringLiteral("✅")));
    m_act_validar_deck->setToolTip(tr("Validar deck (atual ou escolhido) — Ctrl+Shift+V"));
    connect(m_act_validar_deck, &QAction::triggered, this,
            &JanelaPrincipal::validarDeckEscolhendoSeNecessario);

    // VGC actions — todas vão pra m_aba_vgc + selecionam sub-página
    m_act_vgc_visao = new QAction(tr("Visão geral"), this);
    m_act_vgc_visao->setIcon(iconeEmoji(QStringLiteral("🎮")));
    m_act_vgc_visao->setToolTip(tr("VGC — visão geral"));
    connect(m_act_vgc_visao, &QAction::triggered, this, [this]() {
        mostrarModoVgc();
        if (m_aba_vgc) m_aba_vgc->mostrarVisaoGeral();
    });

    m_act_vgc_regras = new QAction(tr("Regras de torneio"), this);
    m_act_vgc_regras->setIcon(iconeEmoji(QStringLiteral("📜")));
    m_act_vgc_regras->setToolTip(tr("VGC — regras de torneio (4 vs 4 doubles)"));
    connect(m_act_vgc_regras, &QAction::triggered, this, [this]() {
        mostrarModoVgc();
        if (m_aba_vgc) m_aba_vgc->mostrarRegras();
    });

    m_act_vgc_equipe = new QAction(tr("Construção de equipe"), this);
    m_act_vgc_equipe->setIcon(iconeEmoji(QStringLiteral("👥")));
    m_act_vgc_equipe->setToolTip(tr("VGC — construção de equipe (EVs / IVs / Naturezas)"));
    connect(m_act_vgc_equipe, &QAction::triggered, this, [this]() {
        mostrarModoVgc();
        if (m_aba_vgc) m_aba_vgc->mostrarEquipe();
    });

    m_act_vgc_estrategias = new QAction(tr("Estratégias e papéis"), this);
    m_act_vgc_estrategias->setIcon(iconeEmoji(QStringLiteral("⚔️")));
    m_act_vgc_estrategias->setToolTip(tr("VGC — estratégias e papéis"));
    connect(m_act_vgc_estrategias, &QAction::triggered, this, [this]() {
        mostrarModoVgc();
        if (m_aba_vgc) m_aba_vgc->mostrarEstrategias();
    });

    m_act_vgc_recursos = new QAction(tr("Recursos do app para VGC"), this);
    m_act_vgc_recursos->setIcon(iconeEmoji(QStringLiteral("🛠️")));
    m_act_vgc_recursos->setToolTip(tr("VGC — recursos do app (em construção)"));
    connect(m_act_vgc_recursos, &QAction::triggered, this, [this]() {
        mostrarModoVgc();
        if (m_aba_vgc) m_aba_vgc->mostrarRecursosApp();
    });

    m_act_tema_cicla = new QAction(tr("Alternar tema"), this);
    m_act_tema_cicla->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_T));  // F42 A3
    m_act_tema_cicla->setToolTip(tr("Alternar tema (Claro / Escuro / Auto) — Ctrl+Shift+T"));
    // Ícone real é definido em atualizarBotaoTema (sun/moon/os_dois) com base no modo atual.
    connect(m_act_tema_cicla, &QAction::triggered, this, &JanelaPrincipal::ciclarTema);

    // F31: idioma (botão de toolbar com QMenu de seleção rápida).
    m_act_idioma = new QAction(this);
    m_act_idioma->setIcon(iconeEmoji(QStringLiteral("🌐")));
    m_act_idioma->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));  // F42 A4
    {
        const QString resolvido = apresentacao::idioma::resolvidoDoSettings();
        m_act_idioma->setText(tr("Idioma da interface"));
        m_act_idioma->setToolTip(
            tr("Idioma: %1 — clique ou Ctrl+Shift+L")
                .arg(apresentacao::idioma::nomeAmigavel(resolvido)));
    }
    connect(m_act_idioma, &QAction::triggered, this, &JanelaPrincipal::abrirMenuIdioma);

    // Configurações e Ajuda — emojis coloridos consistentes com o restante.
    m_act_configuracoes->setIcon(iconeEmoji(QStringLiteral("⚙️")));
    m_act_ajuda->setIcon(iconeEmoji(QStringLiteral("❓")));

    // Arquivo
    auto* m_arquivo = menu_bar->addMenu(tr("&Arquivo"));
    m_arquivo->addAction(m_act_configuracoes);
    m_arquivo->addSeparator();

    // F42 A1: fechar aba/voltar à TelaInicial — Ctrl+W canônico universal.
    auto* a_fechar_aba = m_arquivo->addAction(tr("&Fechar aba"));
    a_fechar_aba->setShortcut(QKeySequence::Close);  // Ctrl+W
    a_fechar_aba->setToolTip(tr("Voltar à tela inicial — Ctrl+W"));
    connect(a_fechar_aba, &QAction::triggered, this, &JanelaPrincipal::fecharAbaAtiva);

    m_arquivo->addSeparator();

    auto* a_sair = m_arquivo->addAction(tr("Sai&r"));
    a_sair->setShortcut(QKeySequence::Quit);  // Ctrl+Q
    a_sair->setMenuRole(QAction::QuitRole);
    connect(a_sair, &QAction::triggered, this, &QWidget::close);

    // TCG (substitui antigo "Modo > TCG")
    auto* m_tcg = menu_bar->addMenu(tr("&TCG"));
    m_tcg->addAction(m_act_busca);
    m_tcg->addAction(m_act_decks);
    m_tcg->addAction(m_act_deckbuilder);
    m_tcg->addSeparator();
    m_tcg->addAction(m_act_importar_deck);
    m_tcg->addAction(m_act_exportar_deck);
    m_tcg->addAction(m_act_validar_deck);

    // VGC (substitui antigo "Modo > VGC") — submenus para cada sub-página
    auto* m_vgc = menu_bar->addMenu(tr("&VGC"));
    m_vgc->addAction(m_act_vgc_visao);
    m_vgc->addAction(m_act_vgc_regras);
    m_vgc->addAction(m_act_vgc_equipe);
    m_vgc->addAction(m_act_vgc_estrategias);
    m_vgc->addAction(m_act_vgc_recursos);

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

    // Ajuda
    auto* m_ajuda = menu_bar->addMenu(tr("A&juda"));
    m_ajuda->addAction(m_act_ajuda);
    m_ajuda->addSeparator();
    auto* a_sobre = m_ajuda->addAction(tr("&Sobre…"));
    a_sobre->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_A));  // F42 A2
    a_sobre->setMenuRole(QAction::AboutRole);
    a_sobre->setToolTip(tr("Sobre o aplicativo — Ctrl+Shift+A"));
    connect(a_sobre, &QAction::triggered, this, &JanelaPrincipal::abrirSobre);

    // Botão de tema no canto direito da menu bar (corner widget).
    auto* btn_tema_canto = new QToolButton(menu_bar);
    btn_tema_canto->setObjectName("themeBtn");
    btn_tema_canto->setDefaultAction(m_act_tema_cicla);
    btn_tema_canto->setToolButtonStyle(Qt::ToolButtonIconOnly);
    btn_tema_canto->setAutoRaise(true);
    btn_tema_canto->setIconSize(QSize(28, 28));
    btn_tema_canto->setFixedSize(36, 36);
    menu_bar->setCornerWidget(btn_tema_canto, Qt::TopRightCorner);
    m_btn_tema = btn_tema_canto;  // reaproveitado pelo atualizarBotaoTema legacy
    atualizarBotaoTema();

    // Atualiza o ícone do botão quando o tema muda em qualquer lugar.
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { atualizarBotaoTema(); });
}

void JanelaPrincipal::configurarToolBar()
{
    auto* tb = addToolBar(tr("Principal"));
    tb->setObjectName("toolbarPrincipal");
    tb->setMovable(true);
    // F39 fase 5: apenas ícones — labels viram tooltips no hover.
    tb->setToolButtonStyle(Qt::ToolButtonIconOnly);
    tb->setIconSize(QSize(22, 22));

    auto adicionarLabelSecao = [tb](const QString& texto) {
        auto* lbl = new QLabel(QStringLiteral("  %1  ").arg(texto), tb);
        lbl->setStyleSheet(QStringLiteral(
            "color: palette(mid); font-weight: bold; font-size: 10px; padding: 0 4px;"));
        tb->addWidget(lbl);
    };

    // Seção TCG
    adicionarLabelSecao(tr("TCG"));
    tb->addAction(m_act_busca);
    tb->addAction(m_act_decks);
    tb->addAction(m_act_deckbuilder);
    tb->addAction(m_act_importar_deck);
    tb->addAction(m_act_exportar_deck);
    tb->addAction(m_act_validar_deck);

    // CONTRACT §7.6: separador de seções da toolbar deve ser relâmpago
    // ⚡ com tooltip cômico (não QToolBar::addSeparator linha neutra).
    auto adicionarSeparadorRelampago = [tb, this](const QString& tooltip_comico) {
        auto* relampago = new QLabel(QStringLiteral("⚡"), tb);
        relampago->setStyleSheet(QStringLiteral(
            "font-size: 22px; padding: 0 12px; color: palette(highlight);"));
        relampago->setToolTip(
            QStringLiteral("<span style='font-size:10pt;'>%1</span>")
                .arg(tooltip_comico));
        tb->addWidget(relampago);
    };

    adicionarSeparadorRelampago(
        tr("Não sou um botão! Sou apenas um separador, hehe 😄"));

    // Seção VGC
    adicionarLabelSecao(tr("VGC"));
    tb->addAction(m_act_vgc_visao);
    tb->addAction(m_act_vgc_regras);
    tb->addAction(m_act_vgc_equipe);
    tb->addAction(m_act_vgc_estrategias);
    tb->addAction(m_act_vgc_recursos);

    adicionarSeparadorRelampago(
        tr("Continuo sem ser botão. Agora separo VGC do resto. ⚡"));

    // Spacer empurra ações utilitárias para a direita
    auto* spacer = new QWidget(tb);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);

    // Seção utilitária (sem label — botões falam por si).
    // Tema saiu daqui — agora é corner widget da menu bar.
    tb->addAction(m_act_idioma);
    tb->addAction(m_act_configuracoes);
    tb->addAction(m_act_ajuda);

    // F32.1: aplicar hover-anim opt-in nos QToolButtons que a toolbar
    // criou para cada QAction. widgetForAction retorna nullptr para
    // separadores e widgets adicionados via addWidget — só QActions têm botão.
    const QList<QAction*> acoes_anim = {
        m_act_busca, m_act_decks, m_act_deckbuilder,
        m_act_importar_deck, m_act_exportar_deck, m_act_validar_deck,
        m_act_vgc_visao, m_act_vgc_regras, m_act_vgc_equipe,
        m_act_vgc_estrategias, m_act_vgc_recursos,
        m_act_idioma,
        m_act_configuracoes, m_act_ajuda,
    };
    for (auto* a : acoes_anim) {
        if (auto* w = tb->widgetForAction(a))
            apresentacao::animacoes::aplicarHoverAnim(w);
    }
}

void JanelaPrincipal::fecharAbaAtiva()
{
    // F39 fase 4 (revisão): "fechar aba" agora significa voltar para TelaInicial
    // a partir de qualquer página dinâmica (Pesquisa, Carta, Deckbuilder).
    auto* atual = m_stack->currentWidget();
    if (atual == m_tela_inicial || atual == m_aba_decks || atual == m_aba_vgc) return;
    mostrarTelaInicial();
}

void JanelaPrincipal::alternarTelaCheia()
{
    if (isFullScreen()) showNormal();
    else showFullScreen();
}

// F39: id do deck escolhido pelo usuário no contexto atual, sem abrir diálogo.
// Prioridade: deck aberto no Deckbuilder (memória) → seleção visível na AbaDecks.
// Retorna vazio se nada está disponível e o caller deve abrir DialogoEscolherDeck.
static QString idDeckSelecionadoNoContexto(
    apresentacao::AbaDeckbuilder* deckbuilder,
    apresentacao::AbaDecks* aba_decks,
    QStackedWidget* stack)
{
    if (deckbuilder) return deckbuilder->deckId();
    if (aba_decks && stack && stack->currentWidget() == aba_decks)
        return aba_decks->deckSelecionado();
    return {};
}

void JanelaPrincipal::exportarDeckAtualOuEscolher()
{
    if (m_aba_deckbuilder) {
        m_stack->setCurrentWidget(m_aba_deckbuilder);
        m_aba_deckbuilder->exportarPdf();
        return;
    }
    const QString id_selecionado = idDeckSelecionadoNoContexto(
        m_aba_deckbuilder, m_aba_decks, m_stack);
    if (!id_selecionado.isEmpty()) {
        abrirDeckPorId(id_selecionado);
        if (m_aba_deckbuilder) m_aba_deckbuilder->exportarPdf();
        return;
    }
    // Sem deck aberto — abre diálogo modal não-bloqueante para escolher um.
    auto* dlg = new DialogoEscolherDeck(m_repo_decks, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    connect(dlg, &QDialog::accepted, this, [this, dlg]() {
        const QString id = dlg->deckEscolhido();
        if (id.isEmpty()) return;
        abrirDeckPorId(id);
        if (m_aba_deckbuilder) m_aba_deckbuilder->exportarPdf();
    });
    dlg->open();
}

void JanelaPrincipal::abrirDeckbuilderEscolhendoSeNecessario()
{
    if (m_aba_deckbuilder) {
        m_stack->setCurrentWidget(m_aba_deckbuilder);
        statusBar()->showMessage(
            tr("Deckbuilder: %1").arg(m_aba_deckbuilder->nomeDeck()), 3000);
        return;
    }
    const QString id_selecionado = idDeckSelecionadoNoContexto(
        m_aba_deckbuilder, m_aba_decks, m_stack);
    if (!id_selecionado.isEmpty()) {
        abrirDeckPorId(id_selecionado);
        return;
    }
    auto* dlg = new DialogoEscolherDeck(m_repo_decks, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    connect(dlg, &QDialog::accepted, this, [this, dlg]() {
        const QString id = dlg->deckEscolhido();
        if (!id.isEmpty()) abrirDeckPorId(id);
    });
    dlg->open();
}

void JanelaPrincipal::validarDeckEscolhendoSeNecessario()
{
    auto abrir_resultado = [this](const dominio::Deck& deck) {
        const auto estado = m_servico_deckbuilder->validar(deck);
        auto* dlg_res = new DialogoResultadoValidacao(deck, estado, this);
        dlg_res->setAttribute(Qt::WA_DeleteOnClose);

        connect(dlg_res, &DialogoResultadoValidacao::exportarSolicitado, this,
                [this](const QString& deck_id) {
            abrirDeckPorId(deck_id);
            if (m_aba_deckbuilder) m_aba_deckbuilder->exportarPdf();
        });
        connect(dlg_res, &DialogoResultadoValidacao::editarSolicitado, this,
                [this](const QString& deck_id) {
            abrirDeckPorId(deck_id);
        });
        connect(dlg_res, &DialogoResultadoValidacao::deletarSolicitado, this,
                [this](const QString& deck_id) {
            if (m_aba_deckbuilder && m_aba_deckbuilder->deckId() == deck_id) {
                m_stack->removeWidget(m_aba_deckbuilder);
                m_aba_deckbuilder->deleteLater();
                m_aba_deckbuilder = nullptr;
            }
            m_repo_decks->deletar(deck_id);
            mostrarDecks();
            statusBar()->showMessage(tr("Deck deletado."), 4000);
        });
        dlg_res->open();
    };

    if (m_aba_deckbuilder) {
        const auto deck_opt = m_repo_decks->buscar(m_aba_deckbuilder->deckId());
        if (deck_opt) abrir_resultado(*deck_opt);
        return;
    }

    const QString id_selecionado = idDeckSelecionadoNoContexto(
        m_aba_deckbuilder, m_aba_decks, m_stack);
    if (!id_selecionado.isEmpty()) {
        const auto deck_opt = m_repo_decks->buscar(id_selecionado);
        if (deck_opt) { abrir_resultado(*deck_opt); return; }
    }

    auto* dlg = new DialogoEscolherDeck(m_repo_decks, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    connect(dlg, &QDialog::accepted, this, [this, dlg, abrir_resultado]() {
        const QString id = dlg->deckEscolhido();
        if (id.isEmpty()) return;
        const auto deck_opt = m_repo_decks->buscar(id);
        if (deck_opt) abrir_resultado(*deck_opt);
    });
    dlg->open();
}

void JanelaPrincipal::abrirNovaAbaInicial()
{
    // F39 fase 4 (revisão): "nova aba" → volta para TelaInicial (Pikachu + busca).
    mostrarTelaInicial();
}

void JanelaPrincipal::abrirAbaPesquisa(const QString& consulta)
{
    if (m_aba_pesquisa) {
        m_stack->removeWidget(m_aba_pesquisa);
        m_aba_pesquisa->deleteLater();
        m_aba_pesquisa = nullptr;
    }
    m_aba_pesquisa = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
    connect(m_aba_pesquisa, &AbaPesquisa::cartaSelecionada,
            this, &JanelaPrincipal::abrirAbaCarta);
    m_stack->addWidget(m_aba_pesquisa);
    m_stack->setCurrentWidget(m_aba_pesquisa);

    if (!consulta.isEmpty()) m_aba_pesquisa->pesquisarExterno(consulta);
}

void JanelaPrincipal::abrirAbaPesquisaComCriterios(
    const dominio::CriteriosBusca& criterios)
{
    if (m_aba_pesquisa) {
        m_stack->removeWidget(m_aba_pesquisa);
        m_aba_pesquisa->deleteLater();
        m_aba_pesquisa = nullptr;
    }
    m_aba_pesquisa = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
    connect(m_aba_pesquisa, &AbaPesquisa::cartaSelecionada,
            this, &JanelaPrincipal::abrirAbaCarta);
    m_stack->addWidget(m_aba_pesquisa);
    m_stack->setCurrentWidget(m_aba_pesquisa);
    m_aba_pesquisa->pesquisarComCriterios(criterios);
}

void JanelaPrincipal::mostrarTelaInicial()
{
    if (m_tela_inicial) {
        m_stack->setCurrentWidget(m_tela_inicial);
        // F32.1: fade-in 200ms ao entrar/voltar para a TelaInicial.
        // reanimar() reseta opacity para 0 e cancela animação anterior se em curso.
        apresentacao::animacoes::reanimar(m_tela_inicial, 200);
    }
    if (m_act_modo_tcg) m_act_modo_tcg->setChecked(true);
}

void JanelaPrincipal::mostrarAbas()
{
    // F39 fase 4 (revisão): "modo TCG" volta para TelaInicial (página principal).
    mostrarTelaInicial();
}

void JanelaPrincipal::mostrarDecks()
{
    // F39: ao voltar para a lista de decks, descarta o deck que estava aberto
    // no Deckbuilder — evita estado "fantasma" para ações como Validar/Exportar.
    if (m_aba_deckbuilder) {
        m_stack->removeWidget(m_aba_deckbuilder);
        m_aba_deckbuilder->deleteLater();
        m_aba_deckbuilder = nullptr;
    }
    if (m_aba_decks) m_stack->setCurrentWidget(m_aba_decks);
    if (m_act_modo_tcg) m_act_modo_tcg->setChecked(true);
}

void JanelaPrincipal::mostrarModoVgc()
{
    if (m_aba_vgc) m_stack->setCurrentWidget(m_aba_vgc);
    if (m_act_modo_vgc) m_act_modo_vgc->setChecked(true);
}

void JanelaPrincipal::configurarBarraTitulo()
{
    // F39 fase 4: title bar custom removida. Barra de título agora vem do SO.
    // Ações antes nesta barra (modo TCG/VGC, tema, ajuda, configurações) viraram
    // QActions compartilhadas pelo menu bar e toolbar (ver configurarMenuBar/configurarToolBar).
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
    struct { const char* path; QString tip; } info;
    switch (tema::modoAtual()) {
        case M::Auto:   info = { ":/tema/os_dois.png", tr("Tema: Auto → Claro")   }; break;
        case M::Claro:  info = { ":/tema/sun.png",     tr("Tema: Claro → Escuro") }; break;
        case M::Escuro: info = { ":/tema/moon.png",    tr("Tema: Escuro → Auto")  }; break;
    }
    // F32.1: cross-fade do ícone antigo sobre o novo (250ms).
    QPixmap pix_antigo;
    if (m_btn_tema) pix_antigo = m_btn_tema->icon().pixmap(m_btn_tema->iconSize());

    if (m_act_tema_cicla) {
        m_act_tema_cicla->setIcon(QIcon(info.path));
        m_act_tema_cicla->setToolTip(info.tip);
    }
    if (!m_btn_tema) return;  // F39: m_btn_tema removido com a custom title bar
    m_btn_tema->setIcon(QIcon(info.path));
    m_btn_tema->setText({});
    m_btn_tema->setToolTip(info.tip);

    if (!pix_antigo.isNull()) {
        auto* overlay = new QLabel(m_btn_tema);
        overlay->setPixmap(pix_antigo);
        overlay->setAlignment(Qt::AlignCenter);
        overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
        overlay->setScaledContents(false);
        overlay->resize(m_btn_tema->size());
        overlay->show();
        apresentacao::animacoes::fadeOutEDeletar(overlay, 250);
    }
}

void JanelaPrincipal::abrirAbaCarta(const dominio::CartaPokemon& carta)
{
    if (m_aba_carta) {
        if (m_aba_carta->idCarta() == carta.id) {
            m_stack->setCurrentWidget(m_aba_carta);
            return;
        }
        m_stack->removeWidget(m_aba_carta);
        m_aba_carta->deleteLater();
        m_aba_carta = nullptr;
    }
    m_aba_carta = new AbaCarta(carta, m_servico_cartas, m_servico_resultados,
                               *m_cliente_http, *m_cache,
                               m_repo_decks, m_servico_deckbuilder, this);
    m_stack->addWidget(m_aba_carta);
    m_stack->setCurrentWidget(m_aba_carta);
}

void JanelaPrincipal::fecharAba(int /*index*/)
{
    // F39 fase 4 (revisão): vestigial — sem QTabWidget, não há índice de aba.
}

void JanelaPrincipal::abrirMenuIdioma()
{
    using apresentacao::idioma::VALOR_AUTO;
    using apresentacao::idioma::nomeAmigavel;
    using apresentacao::idioma::resolverLocale;

    QSettings s;
    const QString cfg_atual =
        s.value(::cfg::IDIOMA, QString(VALOR_AUTO)).toString();
    const QString sys_resolvido = resolverLocale(QString(VALOR_AUTO));

    auto* menu = new apresentacao::animacoes::MenuAnimavel(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    auto adicionar = [&](const QString& cfg_value, const QString& rotulo) {
        QAction* a = menu->addAction(rotulo);
        a->setCheckable(true);
        a->setChecked(cfg_value == cfg_atual);
        connect(a, &QAction::triggered, this, [this, cfg_value]() {
            QSettings s2;
            const QString antigo =
                s2.value(::cfg::IDIOMA, QString(VALOR_AUTO)).toString();
            if (cfg_value == antigo) return;
            s2.setValue(::cfg::IDIOMA, cfg_value);
            const QString antigo_resolvido = resolverLocale(antigo);
            const QString novo_resolvido   = resolverLocale(cfg_value);
            if (antigo_resolvido == novo_resolvido) {
                statusBar()->showMessage(
                    tr("Idioma salvo. Sem mudança visual (mesmo locale)."), 4000);
                return;
            }
            DialogoRestartIdioma dlg(novo_resolvido, this);
            if (dlg.exec() == QDialog::Accepted) {
                QProcess::startDetached(
                    qApp->arguments().value(0), qApp->arguments().mid(1));
                qApp->quit();
            }
        });
    };

    adicionar(QString(VALOR_AUTO),
              tr("Auto — %1").arg(nomeAmigavel(sys_resolvido)));
    menu->addSeparator();
    for (const QString& loc : apresentacao::idioma::localesSuportados()) {
        adicionar(loc, nomeAmigavel(loc));
    }

    // Posicionar abaixo do widget que disparou (toolbar QToolButton).
    QWidget* origem = nullptr;
    if (auto* tb = findChild<QToolBar*>(QStringLiteral("toolbarPrincipal"))) {
        origem = tb->widgetForAction(m_act_idioma);
    }
    const QPoint pos = origem
        ? origem->mapToGlobal(QPoint(0, origem->height()))
        : QCursor::pos();
    menu->popup(pos);
}

void JanelaPrincipal::abrirSobre()
{
    auto* dlg = new QDialog(this);
    dlg->setWindowTitle(tr("Sobre o PokemonTCGViewer"));
    dlg->setMinimumSize(720, 600);
    dlg->setAttribute(Qt::WA_DeleteOnClose);

    auto* root = new QVBoxLayout(dlg);
    root->setContentsMargins(20, 20, 20, 14);
    root->setSpacing(12);

    auto* topo = new QHBoxLayout();
    topo->setSpacing(20);

    auto* logo = new QLabel(dlg);
    logo->setPixmap(QPixmap(QStringLiteral(":/app/icon_256.png"))
                        .scaled(140, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignTop);
    topo->addWidget(logo, 0, Qt::AlignTop);

    auto* texto = new QTextBrowser(dlg);
    texto->setOpenExternalLinks(true);
    texto->setObjectName("sobreTexto");

    using M = tema::ModoTema;
    QString rotulo_tema;
    switch (tema::modoAtual()) {
        case M::Claro:  rotulo_tema = tr("Claro");  break;
        case M::Escuro: rotulo_tema = tr("Escuro"); break;
        case M::Auto:   rotulo_tema = tr("Automático"); break;
    }
    const QString janela_std =
        apresentacao::rotacao::janelaAtualDoSettings().join(QStringLiteral(", "));
    const QString versao = QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral("1.0.0") : QCoreApplication::applicationVersion();
    const QString build_em = QStringLiteral(__DATE__ " " __TIME__);

    texto->setHtml(tr(
        "<h2>PokemonTCGViewer</h2>"
        "<p><b>Versão:</b> %1 &nbsp;·&nbsp; <b>Build:</b> %2</p>"
        "<p>Aplicativo desktop para visualização e pesquisa de cartas do Pokémon TCG, "
        "com Deckbuilder, importação/exportação, sinergia baseada em torneios e validação "
        "de regras de construção.</p>"

        "<h3>Estado atual</h3>"
        "<p><b>Tema:</b> %3 &nbsp;·&nbsp; <b>Idioma:</b> pt-br &nbsp;·&nbsp; "
        "<b>Standard:</b> %4</p>"

        "<h3>Tecnologias</h3>"
        "<ul>"
        "<li><b>Linguagem/Framework:</b> C++23, Qt 6 (LGPL-3)</li>"
        "<li><b>Persistência:</b> SQLite (Domínio público)</li>"
        "<li><b>Criptografia:</b> OpenSSL (Apache-2)</li>"
        "<li><b>Tipografia:</b> Inter (SIL OFL)</li>"
        "<li><b>Tema:</b> KDE Breeze Icons (LGPL-3)</li>"
        "</ul>"

        "<h3>Regras &amp; dados</h3>"
        "<ul>"
        "<li><b>Regras:</b> oficiais de "
        "<a href='https://www.pokemon.com/br/jogo-de-cartas-colecionaveis-pokemon/'>"
        "pokemon.com</a></li>"
        "<li><b>API:</b> com chave gratuita obtida de "
        "<a href='https://dev.pokemontcg.io'>dev.pokemontcg.io</a></li>"
        "<li><b>Resultados de torneios:</b> "
        "<a href='https://limitlesstcg.com'>Limitless TCG</a></li>"
        "</ul>"

        "<h3>Equipe</h3>"
        "<ul>"
        "<li><b>Ideia, autoria, design principal, arquitetura, vibe coding básico, "
        "stack, mid/back/fundação:</b> "
        "<a href='https://github.com/DragonDRV'>DragonDRV</a> 🐉</li>"
        "<li><b>UI/UX frontend principal, vibe coding avançado, tokens do Claude Code:</b> "
        "Petrus (pai do DragonDRV ali...)</li>"
        "</ul>"

        "<h3>Recursos visuais</h3>"
        "<ul>"
        "<li><b>Ícone do app:</b> "
        "<a href='https://blog.google/products/gemini/updated-image-editing-model/'>"
        "Nano Banana</a> (modelo de imagem do Google Gemini, "
        "<i>gemini-2.5-flash-image</i>)</li>"
        "<li><b>Ícones dos botões:</b> Noto Color Emoji</li>"
        "<li><b>Pós-processamento:</b> "
        "<a href='https://www.remove.bg'>remove.bg</a> (remoção de fundo)</li>"
        "</ul>"

        "<h3>Claude Code</h3>"
        "<ul>"
        "<li><b>Site:</b> <a href='https://claude.com/claude-code'>"
        "claude.com/claude-code</a></li>"
        "<li><b>Plugin:</b> superpowers</li>"
        "<li><b>Skills:</b> brainstorming, writing-plans, executing-plans, "
        "test-driven-development, finishing-a-development-branch, using-git-worktrees, "
        "tab_pendencias, memo_persistente</li>"
        "<li><b>Hooks:</b> security_reminder_hook</li>"
        "<li><b>Agents:</b> code-architect, code-explorer, code-reviewer, "
        "Explore, Plan, general-purpose</li>"
        "</ul>"

        "<h3>Repositório &amp; licença</h3>"
        "<p><b>Repositório:</b> "
        "<a href='https://codeberg.org/petrinhu/PokemonTCGViewer'>"
        "codeberg.org/petrinhu/PokemonTCGViewer</a></p>"
        "<p><b>Licença:</b> "
        "<a href='https://www.gnu.org/licenses/agpl-3.0.html'>"
        "GNU Affero General Public License v3.0 (AGPL-3.0)</a> — software livre/copyleft: "
        "usar, estudar, modificar e redistribuir (inclusive comercialmente) são permitidos; "
        "derivados e uso em rede exigem disponibilizar o código-fonte sob a mesma licença.</p>"

        "<h3>Contato &amp; reportes (F31 i18n)</h3>"
        "<p>📧 <a href='mailto:petrinhu@yahoo.com.br?subject=PokemonTCGViewer — feedback'>"
        "petrinhu@yahoo.com.br</a><br>"
        "🐉 <a href='https://codeberg.org/petrinhu/PokemonTCGViewer/issues/new?labels=i18n'>"
        "Codeberg Issues (label i18n)</a></p>"
        "<p><i>Reportes de tradução: por favor escreva em "
        "<b>português</b> ou <b>inglês internacional</b> — são os "
        "idiomas que o mantenedor lê com fluência.</i></p>"

        "<p><i>Pokémon e suas marcas pertencem à The Pokémon Company / Nintendo / "
        "Game Freak / Creatures Inc.</i></p>"
        "<p><i>Por favor não me processem, não tenho dinheiro e não ganho nada com isso, "
        "só gastei uns 15 milhões de tokens (isso não é brincadeira!) da Anthropic, "
        "hehe… 😭💸</i></p>")
        .arg(versao, build_em, rotulo_tema,
             janela_std.isEmpty() ? QStringLiteral("—") : janela_std));

    topo->addWidget(texto, 1);
    root->addLayout(topo, 1);

    auto* botoes = new QHBoxLayout();
    botoes->setSpacing(8);

    auto* btn_atualizar = new QPushButton(tr("🔄 Verificar atualizações"), dlg);
    btn_atualizar->setToolTip(tr("Em construção, aguarde a versão 2.0"));
    connect(btn_atualizar, &QPushButton::clicked, dlg, [this, dlg]() {
        QMessageBox::information(dlg,
            tr("Verificar atualizações"),
            tr("Em construção, aguarde a versão 2.0."));
    });

    auto* btn_bug = new QPushButton(tr("🐛 Reportar bug"), dlg);
    btn_bug->setToolTip(tr("Abre a página de issues do repositório"));
    connect(btn_bug, &QPushButton::clicked, dlg, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral(
            "https://codeberg.org/petrinhu/PokemonTCGViewer/issues")));
    });

    auto* btn_fechar = new QPushButton(tr("Fechar"), dlg);
    btn_fechar->setObjectName("primary");
    connect(btn_fechar, &QPushButton::clicked, dlg, &QDialog::accept);

    botoes->addWidget(btn_atualizar);
    botoes->addWidget(btn_bug);
    botoes->addStretch();
    botoes->addWidget(btn_fechar);
    root->addLayout(botoes);

    dlg->open();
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
