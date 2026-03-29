#include "janela_principal.h"

#include "apresentacao/tema/tema.h"
#include "apresentacao/widgets/aba_pesquisa.h"
#include "apresentacao/widgets/aba_carta.h"
#include "apresentacao/dialogos/dialogo_configuracoes.h"
#include "infraestrutura/repositorios/repositorio_cartas_tcgdex.h"
#include "infraestrutura/repositorios/repositorio_cartas_scrydex.h"
#include "infraestrutura/repositorios/repositorio_cartas_composto.h"
#include "infraestrutura/repositorios/repositorio_resultados_limitless.h"

#include <QApplication>
#include <QVBoxLayout>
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
    if (!m_banco.inicializar()) {
        qCritical() << "JanelaPrincipal: falha ao inicializar banco de dados";
        return;
    }

    m_cache              = new infraestrutura::GerenciadorCacheCartas(m_banco.banco());
    m_gerenciador_chaves = new infraestrutura::GerenciadorChaves(m_banco.banco());
    m_gerenciador_chaves->inicializar();
    m_cliente_http       = new infraestrutura::ClienteHttp(this);

    auto tcgdex  = std::make_unique<infraestrutura::RepositorioCartasTcgdex>(
        *m_cliente_http, *m_cache);
    auto scrydex = std::make_unique<infraestrutura::RepositorioCartasScrydex>(
        *m_cliente_http, *m_cache);
    auto composto = std::make_shared<infraestrutura::RepositorioCartasComposto>(
        std::move(tcgdex), std::move(scrydex));

    m_servico_cartas = std::make_shared<servico::ServicoConsultaCartas>(composto);

    auto rep_limitless = std::make_shared<infraestrutura::RepositorioResultadosLimitless>(
        *m_cliente_http, *m_cache, *m_gerenciador_chaves);
    m_servico_resultados = std::make_shared<servico::ServicoResultadosCompetitivos>(rep_limitless);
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

    // Separador visual entre barra de título e as abas
    auto* separador = new QFrame(centralWidget);
    separador->setObjectName("separador");
    separador->setFixedHeight(1);
    separador->setFrameShape(QFrame::NoFrame);

    m_tab_widget = new QTabWidget(centralWidget);
    m_tab_widget->setTabsClosable(true);
    m_tab_widget->setMovable(true);
    connect(m_tab_widget, &QTabWidget::tabCloseRequested,
            this, &JanelaPrincipal::fecharAba);

    // Botão nova aba (+) no canto do TabWidget
    m_btn_nova_aba = new QToolButton();
    m_btn_nova_aba->setObjectName("novaAba");
    m_btn_nova_aba->setText("+");
    m_btn_nova_aba->setFixedSize(34, 34);
    connect(m_btn_nova_aba, &QToolButton::clicked, this, [this]() {
        auto* aba = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
        connect(aba, &AbaPesquisa::cartaSelecionada,
                this, &JanelaPrincipal::abrirAbaCarta);
        m_tab_widget->addTab(aba, "Pesquisa");
        m_tab_widget->setCurrentWidget(aba);
    });

    auto* cornerWrapper = new QWidget(m_tab_widget);
    auto* cornerLayout  = new QHBoxLayout(cornerWrapper);
    cornerLayout->setContentsMargins(4, 0, 8, 0);
    cornerLayout->addWidget(m_btn_nova_aba);
    m_tab_widget->setCornerWidget(cornerWrapper, Qt::TopRightCorner);

    layoutCentral->addWidget(m_barra_titulo);
    layoutCentral->addWidget(separador);
    layoutCentral->addWidget(m_tab_widget);
    setCentralWidget(centralWidget);

    // Aba de pesquisa inicial
    auto* abaInicial = new AbaPesquisa(m_servico_cartas, *m_cliente_http, *m_cache, this);
    connect(abaInicial, &AbaPesquisa::cartaSelecionada,
            this, &JanelaPrincipal::abrirAbaCarta);
    m_tab_widget->addTab(abaInicial, "Pesquisa");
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
        "background: #e74c3c; border-radius: 4px; color: #fff; font-weight: bold;");
    lblIcone->setAlignment(Qt::AlignCenter);
    lblIcone->setText("P");

    auto* lblTitulo = new QLabel("PokemonTCGViewer", this);

    m_btn_tema = new QToolButton(this);
    m_btn_tema->setObjectName("themeBtn");
    m_btn_tema->setIconSize(QSize(24, 24));
    m_btn_tema->setFixedSize(36, 36);
    atualizarBotaoTema();
    connect(m_btn_tema, &QToolButton::clicked, this, &JanelaPrincipal::ciclarTema);

    m_btn_configuracoes = new QPushButton("Configurações", this);
    connect(m_btn_configuracoes, &QPushButton::clicked,
            this, &JanelaPrincipal::abrirConfiguracoes);

    layout->addWidget(lblIcone);
    layout->addWidget(lblTitulo);
    layout->addStretch();
    layout->addWidget(m_btn_tema);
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
                             *m_cliente_http, *m_cache, this);
    const QString titulo = QString("%1 %2")
        .arg(carta.nome)
        .arg(carta.numero_impresso.isEmpty() ? carta.numero : carta.numero_impresso);

    m_tab_widget->addTab(aba, titulo);
    m_tab_widget->setCurrentWidget(aba);
}

void JanelaPrincipal::fecharAba(int index)
{
    if (m_tab_widget->count() <= 1) return;
    QWidget* w = m_tab_widget->widget(index);
    m_tab_widget->removeTab(index);
    w->deleteLater();
}

void JanelaPrincipal::abrirConfiguracoes()
{
    DialogoConfiguracoes dlg(*m_gerenciador_chaves, this);
    dlg.exec();
}

} // namespace apresentacao
