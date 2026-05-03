#include "dialogo_configuracoes.h"
#include "apresentacao/configuracoes/chaves_settings.h"
#include "apresentacao/configuracoes/idioma.h"
#include "apresentacao/dialogos/dialogo_restart_idioma.h"
#include "apresentacao/rotacao/notificador.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"
#include "dominio/regulacao.h"

#include <QApplication>
#include <QCloseEvent>
#include <QLocale>
#include <QProcess>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QShortcut>
#include <QVBoxLayout>

namespace apresentacao {

DialogoConfiguracoes::DialogoConfiguracoes(
    dominio::IGerenciadorChaves& chaves,
    QWidget* parent)
    : QDialog(parent), m_chaves(chaves)
{
    configurarLayout();
    retranslateUi();
    carregarChavesSalvas();
    sincronizarRadioComModo();
    tirarSnapshot();
    {
        QSettings s;
        const QByteArray geom = s.value(cfg::CONFIG_GEOMETRIA).toByteArray();
        if (!geom.isEmpty()) restoreGeometry(geom);
    }

    // Sincronização com o #themeBtn do header (B1 + design §Sincronização).
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { sincronizarRadioComModo(); });
}

void DialogoConfiguracoes::changeEvent(QEvent* e)
{
    if (e->type() == QEvent::LanguageChange) retranslateUi();   // A2
    QDialog::changeEvent(e);
}

void DialogoConfiguracoes::configurarLayout()
{
    setMinimumSize(680, 480);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    // --- Barra de busca Ctrl+F ---
    auto* barraBusca = new QWidget(this);
    auto* layoutBusca = new QHBoxLayout(barraBusca);
    layoutBusca->setContentsMargins(8, 8, 8, 4);
    m_campo_busca = new QLineEdit(barraBusca);
    m_campo_busca->setObjectName("campoBuscaConfig");
    m_campo_busca->setClearButtonEnabled(true);
    new QShortcut(QKeySequence(QStringLiteral("Ctrl+F")), this,
                  [this]() { m_campo_busca->setFocus(); m_campo_busca->selectAll(); });
    layoutBusca->addWidget(m_campo_busca);
    rootLayout->addWidget(barraBusca);

    // --- Corpo: sidebar + stack ---
    auto* corpo = new QWidget(this);
    auto* layoutCorpo = new QHBoxLayout(corpo);
    layoutCorpo->setSpacing(0);
    layoutCorpo->setContentsMargins(0, 0, 0, 0);

    m_sidebar = new QListWidget(corpo);
    m_sidebar->setObjectName("configSidebar");
    m_sidebar->setFixedWidth(190);
    m_sidebar->setFrameShape(QFrame::NoFrame);
    m_sidebar->setSpacing(2);

    m_stack_paginas = new QStackedWidget(corpo);
    m_stack_paginas->setContentsMargins(16, 8, 16, 8);

    m_stack_paginas->addWidget(criarPaginaApis());
    m_stack_paginas->addWidget(criarPaginaAparencia());
    m_stack_paginas->addWidget(criarPaginaRegulacao());
    m_stack_paginas->addWidget(criarPaginaIdioma());
    m_stack_paginas->addWidget(criarPaginaStub(tr("Cache & Rede")));
    m_stack_paginas->addWidget(criarPaginaStub(tr("Atalhos")));
    m_stack_paginas->addWidget(criarPaginaStub(tr("Privacidade")));
    m_stack_paginas->addWidget(criarPaginaStub(tr("Avançado")));

    auto* separadorV = new QFrame(corpo);
    separadorV->setFrameShape(QFrame::VLine);
    separadorV->setFrameShadow(QFrame::Sunken);

    layoutCorpo->addWidget(m_sidebar);
    layoutCorpo->addWidget(separadorV);
    layoutCorpo->addWidget(m_stack_paginas, 1);
    rootLayout->addWidget(corpo, 1);

    // --- Separador horizontal ---
    auto* separadorH = new QFrame(this);
    separadorH->setFrameShape(QFrame::HLine);
    separadorH->setFrameShadow(QFrame::Sunken);
    rootLayout->addWidget(separadorH);

    // --- Rodapé ---
    auto* rodape = new QWidget(this);
    auto* layoutRodape = new QHBoxLayout(rodape);
    layoutRodape->setContentsMargins(16, 8, 16, 8);

    m_btn_restaurar = new QPushButton(rodape);
    m_btn_restaurar->setObjectName("secondary");

    m_btn_cancelar = new QPushButton(rodape);

    m_btn_aplicar = new QPushButton(rodape);
    m_btn_aplicar->setObjectName("primary");
    m_btn_aplicar->setEnabled(false);

    m_btn_ok = new QPushButton(rodape);
    m_btn_ok->setObjectName("primary");

    connect(m_btn_restaurar, &QPushButton::clicked, this,
            &DialogoConfiguracoes::restaurarPadroes);
    connect(m_btn_cancelar, &QPushButton::clicked, this,
            &DialogoConfiguracoes::reject);
    connect(m_btn_aplicar, &QPushButton::clicked, this,
            &DialogoConfiguracoes::aplicar);
    connect(m_btn_ok, &QPushButton::clicked, this, [this]() {
        aplicar();
        if (!estaModificado()) accept();
    });

    layoutRodape->addWidget(m_btn_restaurar);
    layoutRodape->addStretch();
    layoutRodape->addWidget(m_btn_cancelar);
    layoutRodape->addWidget(m_btn_aplicar);
    layoutRodape->addWidget(m_btn_ok);
    rootLayout->addWidget(rodape);

    // --- Sidebar: categorias e navegação ---
    const QStringList categorias = {
        tr("APIs & Chaves"), tr("Aparência"), tr("Regulação Standard"),
        tr("Idioma"), tr("Cache & Rede"), tr("Atalhos"),
        tr("Privacidade"), tr("Avançado")
    };
    for (const auto& cat : categorias)
        m_sidebar->addItem(cat);

    connect(m_sidebar, &QListWidget::currentRowChanged,
            m_stack_paginas, &QStackedWidget::setCurrentIndex);
    m_sidebar->setCurrentRow(0);

    connect(m_campo_busca, &QLineEdit::textChanged, this, [this](const QString& txt) {
        for (int i = 0; i < m_sidebar->count(); ++i)
            m_sidebar->item(i)->setHidden(
                !txt.isEmpty() &&
                !m_sidebar->item(i)->text().contains(txt, Qt::CaseInsensitive));
    });
}

void DialogoConfiguracoes::retranslateUi()
{
    // A1 + A2: todas as strings visíveis com tr() + contexto, num único método
    // chamado em changeEvent(LanguageChange) e no construtor.
    setWindowTitle(tr("Configurações"));

    m_grupo_info->setTitle(tr("APIs públicas (sem chave necessária)"));
    m_lbl_tcgdex->setText( tr("TCGdex  —  api.tcgdex.net/v2  (primária)"));
    m_lbl_scrydex->setText(tr("Scrydex  —  api.scrydex.com/pokemon/v1  (fallback)"));

    m_grupo_limitless->setTitle(tr("Limitless TCG — play.limitlesstcg.com/api"));
    m_campo_limitless->setPlaceholderText(
        tr("Cole sua API Key aqui (opcional — eleva rate limit)"));
    m_status_limitless->setText(tr("Nenhuma chave salva"));
    m_btn_limpar_limitless->setText(tr("Remover chave"));
    m_lbl_limitless_nota->setText(
        tr("Sem chave: rate limit padrão — resultados de torneios disponíveis.\n"
           "Com chave aprovada: limite elevado + endpoint /decks disponível."));

    m_grupo_aparencia->setTitle(tr("Aparência"));
    m_lbl_aparencia_descricao->setText(
        tr("Tema do app. \"Automático\" segue a configuração do sistema."));
    m_radio_claro->setText( tr("Claro",      "tema: forçar Light"));
    m_radio_escuro->setText(tr("Escuro",     "tema: forçar Dark"));
    m_radio_auto->setText(  tr("Automático", "tema: seguir SO"));

    m_grupo_idioma->setTitle(tr("Idioma"));
    m_lbl_idioma->setText(tr("Idioma:"));
    m_combo_idioma->setToolTip(
        tr("Idioma da interface. A troca exige reiniciar o aplicativo."));

    m_grupo_regulacao->setTitle(tr("Regulação Standard"));
    m_lbl_regulacao_atual->setText(tr("Marca atual:"));
    m_campo_regulacao_atual->setToolTip(
        tr("Letra A–Z da marca de regulação mais recente do Standard. Padrão atual: J."));
    m_lbl_regulacao_anteriores->setText(tr("Marcas anteriores válidas:"));
    m_spin_regulacao_anteriores->setToolTip(
        tr("Quantas marcas antes da atual também valem no Standard. Padrão: 2."));
    m_lbl_regulacao_janela->setText(tr("Janela calculada:"));
    m_campo_regulacao_janela->setToolTip(
        tr("Lista de marcas válidas no Standard atual (calculado automaticamente)."));

    if (m_btn_restaurar) m_btn_restaurar->setText(tr("Restaurar padrões"));
    if (m_btn_aplicar)   m_btn_aplicar->setText(  tr("Aplicar"));
    if (m_btn_ok)        m_btn_ok->setText(        tr("OK"));
    if (m_campo_busca)   m_campo_busca->setPlaceholderText(tr("Buscar configuração…  Ctrl+F"));
    if (m_btn_cancelar)  m_btn_cancelar->setText(tr("Cancelar"));
}

void DialogoConfiguracoes::carregarChavesSalvas()
{
    const QString chave = m_chaves.recuperarChave("limitless");
    if (!chave.isEmpty()) {
        m_campo_limitless->setPlaceholderText(tr("Chave salva (oculta por segurança)"));
        m_status_limitless->setText(tr("Chave configurada"));
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::positivo()));
    }
}

void DialogoConfiguracoes::sincronizarRadioComModo()
{
    using M = tema::ModoTema;
    QRadioButton* alvo = nullptr;
    switch (tema::modoAtual()) {
        case M::Claro:  alvo = m_radio_claro;  break;
        case M::Escuro: alvo = m_radio_escuro; break;
        case M::Auto:   alvo = m_radio_auto;   break;
    }
    if (!alvo || alvo->isChecked()) return;
    QSignalBlocker bloq(m_grupo_radio_aparencia);
    alvo->setChecked(true);
}

bool DialogoConfiguracoes::verificarTrocaIdioma()
{
    QSettings s;
    const QString antigo =
        s.value(cfg::IDIOMA, QString(apresentacao::idioma::VALOR_AUTO)).toString();
    const QString novo = m_combo_idioma->currentData().toString();
    if (novo.isEmpty()) return false;

    // Sempre persistir a escolha do usuário ("auto" vs explícito é
    // significativo mesmo quando ambos resolvem para o mesmo locale).
    if (novo != antigo) s.setValue(cfg::IDIOMA, novo);

    // Restart só é necessário se o locale efetivo mudou.
    const QString antigo_resolvido = apresentacao::idioma::resolverLocale(antigo);
    const QString novo_resolvido   = apresentacao::idioma::resolverLocale(novo);
    if (antigo_resolvido == novo_resolvido) return false;

    DialogoRestartIdioma dlg(novo_resolvido, this);
    const int resp = dlg.exec();
    if (resp != QDialog::Accepted) return false;

    QProcess::startDetached(
        qApp->arguments().value(0), qApp->arguments().mid(1));
    qApp->quit();
    return true;
}

void DialogoConfiguracoes::limparChave(const QString& id_servico)
{
    if (m_chaves.removerChave(id_servico)) {
        m_campo_limitless->clear();
        m_campo_limitless->setPlaceholderText(tr("Cole sua API Key aqui (opcional)"));
        m_status_limitless->setText(tr("Nenhuma chave salva"));
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::subTexto()));
        QMessageBox::information(this, tr("Removida"), tr("Chave removida com sucesso."));
    }
}

void DialogoConfiguracoes::persistirGeometria()
{
    QSettings s;
    s.setValue(cfg::CONFIG_GEOMETRIA, saveGeometry());
}

void DialogoConfiguracoes::reject()
{
    persistirGeometria();
    if (estaModificado()) {
        const auto resp = QMessageBox::question(this,
            tr("Descartar alterações?"),
            tr("Você tem alterações não salvas em APIs & Chaves ou Idioma.\n"
               "Descartar e fechar?"),
            QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Cancel);
        if (resp != QMessageBox::Discard) return;
    }
    QDialog::reject();
}

void DialogoConfiguracoes::closeEvent(QCloseEvent* e)
{
    persistirGeometria();
    if (estaModificado()) {
        e->ignore();
        reject();
        return;
    }
    QDialog::closeEvent(e);
}

void DialogoConfiguracoes::aplicar()
{
    const QString chave = m_campo_limitless->text().trimmed();
    if (!chave.isEmpty()) {
        if (m_chaves.salvarChave("limitless", chave)) {
            m_campo_limitless->clear();
            m_campo_limitless->setPlaceholderText(tr("Chave salva (oculta por segurança)"));
            m_status_limitless->setText(tr("Chave configurada"));
            m_status_limitless->setStyleSheet(
                QString("color: %1; font-size: 12px;").arg(tema::positivo()));
        } else {
            QMessageBox::warning(this, tr("Erro"),
                tr("Falha ao salvar a chave no banco de dados."));
            return;
        }
    }
    verificarTrocaIdioma();
    tirarSnapshot();
    atualizarBotaoAplicar();
}

void DialogoConfiguracoes::restaurarPadroes()
{
    const auto resp = QMessageBox::question(this, tr("Restaurar padrões"),
        tr("Restaurar regulação Standard para J com 2 marcas anteriores?\n"
           "(Idioma e chave API não são alterados.)"),
        QMessageBox::RestoreDefaults | QMessageBox::Cancel,
        QMessageBox::Cancel);
    if (resp != QMessageBox::RestoreDefaults) return;
    m_campo_regulacao_atual->setText(QStringLiteral("J"));
    m_spin_regulacao_anteriores->setValue(2);
}

QWidget* DialogoConfiguracoes::criarPaginaApis() {
    auto* pag = new QWidget(this);
    auto* layout = new QVBoxLayout(pag);
    layout->setSpacing(12);

    m_grupo_info = new QGroupBox(pag);
    auto* layoutInfo = new QVBoxLayout(m_grupo_info);
    m_lbl_tcgdex  = new QLabel(pag);
    m_lbl_scrydex = new QLabel(pag);
    m_lbl_tcgdex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    m_lbl_scrydex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    layoutInfo->addWidget(m_lbl_tcgdex);
    layoutInfo->addWidget(m_lbl_scrydex);
    layout->addWidget(m_grupo_info);

    m_grupo_limitless = new QGroupBox(pag);
    auto* layoutLimitless = new QFormLayout(m_grupo_limitless);
    layoutLimitless->setSpacing(8);

    m_campo_limitless = new QLineEdit(pag);
    m_campo_limitless->setObjectName("campoLimitless");
    m_campo_limitless->setEchoMode(QLineEdit::Password);

    m_status_limitless = new QLabel(pag);
    m_status_limitless->setStyleSheet(
        QString("color: %1; font-size: 12px;").arg(tema::subTexto()));

    m_btn_limpar_limitless = new QPushButton(pag);
    m_btn_limpar_limitless->setObjectName("danger");
    connect(m_btn_limpar_limitless, &QPushButton::clicked, this, [this]() {
        limparChave("limitless");
    });
    connect(m_campo_limitless, &QLineEdit::textChanged, this,
            [this](const QString&) { atualizarBotaoAplicar(); });

    auto* layoutStatusLimitless = new QHBoxLayout();
    layoutStatusLimitless->addWidget(m_status_limitless);
    layoutStatusLimitless->addStretch();
    layoutStatusLimitless->addWidget(m_btn_limpar_limitless);

    layoutLimitless->addRow(QStringLiteral("API Key:"), m_campo_limitless);
    layoutLimitless->addRow(QString(), layoutStatusLimitless);

    m_lbl_limitless_nota = new QLabel(pag);
    m_lbl_limitless_nota->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_limitless_nota->setWordWrap(true);
    layoutLimitless->addRow(m_lbl_limitless_nota);
    layout->addWidget(m_grupo_limitless);
    layout->addStretch();
    return pag;
}

QWidget* DialogoConfiguracoes::criarPaginaAparencia() {
    auto* pag = new QWidget(this);
    auto* layout = new QVBoxLayout(pag);
    layout->setSpacing(8);

    m_grupo_aparencia = new QGroupBox(pag);
    auto* layoutAparencia = new QVBoxLayout(m_grupo_aparencia);

    m_lbl_aparencia_descricao = new QLabel(pag);
    m_lbl_aparencia_descricao->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_aparencia_descricao->setWordWrap(true);
    layoutAparencia->addWidget(m_lbl_aparencia_descricao);

    m_radio_claro  = new QRadioButton(pag);
    m_radio_escuro = new QRadioButton(pag);
    m_radio_auto   = new QRadioButton(pag);
    m_radio_claro->setObjectName("aparenciaRadioClaro");
    m_radio_escuro->setObjectName("aparenciaRadioEscuro");
    m_radio_auto->setObjectName("aparenciaRadioAuto");

    m_grupo_radio_aparencia = new QButtonGroup(this);
    m_grupo_radio_aparencia->addButton(m_radio_claro,  0);
    m_grupo_radio_aparencia->addButton(m_radio_escuro, 1);
    m_grupo_radio_aparencia->addButton(m_radio_auto,   2);

    layoutAparencia->addWidget(m_radio_claro);
    layoutAparencia->addWidget(m_radio_escuro);
    layoutAparencia->addWidget(m_radio_auto);

    connect(m_grupo_radio_aparencia, &QButtonGroup::idToggled, this,
            [](int id, bool checked) {
        if (!checked) return;
        using M = tema::ModoTema;
        switch (id) {
            case 0: tema::definirModo(M::Claro);  break;
            case 1: tema::definirModo(M::Escuro); break;
            case 2: tema::definirModo(M::Auto);   break;
        }
    });

    layout->addWidget(m_grupo_aparencia);
    layout->addStretch();
    return pag;
}

QWidget* DialogoConfiguracoes::criarPaginaRegulacao() {
    auto* pag = new QWidget(this);
    auto* layout = new QVBoxLayout(pag);

    m_grupo_regulacao = new QGroupBox(pag);
    auto* layoutRegulacao = new QFormLayout(m_grupo_regulacao);
    layoutRegulacao->setSpacing(8);

    m_lbl_regulacao_atual = new QLabel(pag);
    m_campo_regulacao_atual = new QLineEdit(pag);
    m_campo_regulacao_atual->setObjectName("regulacaoAtual");
    m_campo_regulacao_atual->setMaxLength(1);
    m_campo_regulacao_atual->setMaximumWidth(50);
    auto* validador = new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[A-Za-z]?$")), m_campo_regulacao_atual);
    m_campo_regulacao_atual->setValidator(validador);

    connect(m_campo_regulacao_atual, &QLineEdit::editingFinished, this, [this]() {
        const bool vazio = m_campo_regulacao_atual->text().isEmpty();
        m_campo_regulacao_atual->setStyleSheet(
            vazio ? QString("border: 1px solid %1;").arg(tema::negativo()) : QString());
    });

    m_lbl_regulacao_anteriores = new QLabel(pag);
    m_spin_regulacao_anteriores = new QSpinBox(pag);
    m_spin_regulacao_anteriores->setObjectName("regulacaoAnteriores");
    m_spin_regulacao_anteriores->setRange(0, 25);
    m_spin_regulacao_anteriores->setMaximumWidth(80);

    m_lbl_regulacao_janela = new QLabel(pag);
    m_campo_regulacao_janela = new QLineEdit(pag);
    m_campo_regulacao_janela->setObjectName("regulacaoJanela");
    m_campo_regulacao_janela->setReadOnly(true);
    m_campo_regulacao_janela->setStyleSheet(
        QString("color: %1; background: transparent;").arg(tema::positivo()));

    layoutRegulacao->addRow(m_lbl_regulacao_atual, m_campo_regulacao_atual);
    layoutRegulacao->addRow(m_lbl_regulacao_anteriores, m_spin_regulacao_anteriores);
    layoutRegulacao->addRow(m_lbl_regulacao_janela, m_campo_regulacao_janela);

    {
        QSettings s;
        m_campo_regulacao_atual->setText(
            s.value(cfg::ROTACAO_ATUAL, QStringLiteral("J")).toString().toUpper());
        m_spin_regulacao_anteriores->setValue(s.value(cfg::ROTACAO_ANTERIORES, 2).toInt());
    }

    auto recalcular_e_persistir = [this]() {
        const QString atual = m_campo_regulacao_atual->text().toUpper();
        if (atual != m_campo_regulacao_atual->text()) {
            QSignalBlocker bloq(m_campo_regulacao_atual);
            m_campo_regulacao_atual->setText(atual);
        }
        const int anteriores = m_spin_regulacao_anteriores->value();
        const auto janela = dominio::regulacao::calcularJanela(atual, anteriores);
        m_campo_regulacao_janela->setText(janela.join(QStringLiteral(", ")));
        QSettings s;
        s.setValue(cfg::ROTACAO_ATUAL, atual);
        s.setValue(cfg::ROTACAO_ANTERIORES, anteriores);
        rotacao::Notificador::instancia().emitirJanelaMudou(janela);
    };

    connect(m_campo_regulacao_atual, &QLineEdit::textChanged,
            this, [recalcular_e_persistir](const QString&) { recalcular_e_persistir(); });
    connect(m_spin_regulacao_anteriores, &QSpinBox::valueChanged,
            this, [recalcular_e_persistir](int) { recalcular_e_persistir(); });
    recalcular_e_persistir();

    layout->addWidget(m_grupo_regulacao);
    layout->addStretch();
    return pag;
}

QWidget* DialogoConfiguracoes::criarPaginaIdioma() {
    auto* pag = new QWidget(this);
    auto* layout = new QVBoxLayout(pag);

    m_grupo_idioma = new QGroupBox(pag);
    auto* layoutIdioma = new QFormLayout(m_grupo_idioma);
    layoutIdioma->setSpacing(8);

    m_lbl_idioma = new QLabel(pag);
    m_combo_idioma = new QComboBox(pag);
    m_combo_idioma->setObjectName("idiomaCombo");
    {
        const QString sys_resolvido =
            apresentacao::idioma::resolverLocale(
                QString(apresentacao::idioma::VALOR_AUTO));
        m_combo_idioma->addItem(
            tr("Auto — %1").arg(apresentacao::idioma::nomeAmigavel(sys_resolvido)),
            QString(apresentacao::idioma::VALOR_AUTO));
        for (const QString& loc : apresentacao::idioma::localesSuportados()) {
            m_combo_idioma->addItem(apresentacao::idioma::nomeAmigavel(loc), loc);
        }
        QSettings s;
        const QString atual =
            s.value(cfg::IDIOMA, QString(apresentacao::idioma::VALOR_AUTO)).toString();
        const int idx = m_combo_idioma->findData(atual);
        m_combo_idioma->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    connect(m_combo_idioma, &QComboBox::currentIndexChanged, this,
            [this](int) { atualizarBotaoAplicar(); });

    layoutIdioma->addRow(m_lbl_idioma, m_combo_idioma);
    layout->addWidget(m_grupo_idioma);
    layout->addStretch();
    return pag;
}

QWidget* DialogoConfiguracoes::criarPaginaStub(const QString& titulo) {
    auto* pag = new QWidget(this);
    auto* layout = new QVBoxLayout(pag);
    auto* lbl = new QLabel(
        tr("(%1 — disponível em versão futura)").arg(titulo), pag);
    lbl->setStyleSheet(
        QString("color: %1; font-style: italic;").arg(tema::subTexto()));
    lbl->setAlignment(Qt::AlignCenter);
    layout->addWidget(lbl);
    return pag;
}

void DialogoConfiguracoes::tirarSnapshot() {
    QSettings s;
    m_snapshot.tem_chave_limitless = !m_chaves.recuperarChave("limitless").isEmpty();
    m_snapshot.idioma = s.value(cfg::IDIOMA,
        QString(apresentacao::idioma::VALOR_AUTO)).toString();
}

bool DialogoConfiguracoes::estaModificado() const {
    const bool chave_mudou = !m_campo_limitless->text().trimmed().isEmpty();
    const QString idioma_atual = m_combo_idioma->currentData().toString();
    const bool idioma_mudou = idioma_atual != m_snapshot.idioma;
    return chave_mudou || idioma_mudou;
}

void DialogoConfiguracoes::atualizarBotaoAplicar() {
    if (m_btn_aplicar) m_btn_aplicar->setEnabled(estaModificado());
    atualizarBadges();
}

void DialogoConfiguracoes::atualizarBadges() {
    if (!m_sidebar) return;

    const bool apis_mod   = !m_campo_limitless->text().trimmed().isEmpty();
    const bool idioma_mod =
        m_combo_idioma->currentData().toString() != m_snapshot.idioma;

    // Índices fixos das seções rastreadas (ordem = criarPagina* em configurarLayout)
    constexpr int IDX_APIS   = 0;
    constexpr int IDX_IDIOMA = 3;

    for (int i = 0; i < m_sidebar->count(); ++i) {
        auto* it = m_sidebar->item(i);
        if (!it) continue;

        const bool modificado = (i == IDX_APIS && apis_mod)
                             || (i == IDX_IDIOMA && idioma_mod);

        // Manipula apenas o sufixo ● sem tocar no texto base traduzido
        QString texto = it->text();
        const bool tem_badge = texto.endsWith(QStringLiteral(" ●"));

        if (modificado && !tem_badge)
            it->setText(texto + QStringLiteral(" ●"));
        else if (!modificado && tem_badge)
            it->setText(texto.chopped(2));  // remove " ●" (2 chars: espaço + ●)
    }
}

} // namespace apresentacao
