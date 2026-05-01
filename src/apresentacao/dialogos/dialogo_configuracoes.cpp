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
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QVBoxLayout>

namespace apresentacao {

DialogoConfiguracoes::DialogoConfiguracoes(
    dominio::IGerenciadorChaves& chaves,
    QWidget* parent)
    : QDialog(parent), m_chaves(chaves)
{
    setMinimumWidth(500);
    configurarLayout();
    retranslateUi();
    carregarChavesSalvas();
    sincronizarRadioComModo();
    tirarSnapshot();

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
    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setSpacing(12);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);

    // --- Grupo: APIs sem chave ---
    m_grupo_info = new QGroupBox(this);
    auto* layoutInfo = new QVBoxLayout(m_grupo_info);
    m_lbl_tcgdex  = new QLabel(this);
    m_lbl_scrydex = new QLabel(this);
    m_lbl_tcgdex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    m_lbl_scrydex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    layoutInfo->addWidget(m_lbl_tcgdex);
    layoutInfo->addWidget(m_lbl_scrydex);
    layoutPrincipal->addWidget(m_grupo_info);

    // --- Grupo: Limitless ---
    m_grupo_limitless = new QGroupBox(this);
    auto* layoutLimitless = new QFormLayout(m_grupo_limitless);
    layoutLimitless->setSpacing(8);

    m_campo_limitless = new QLineEdit(this);
    m_campo_limitless->setObjectName("campoLimitless");
    m_campo_limitless->setEchoMode(QLineEdit::Password);

    m_status_limitless = new QLabel(this);
    m_status_limitless->setStyleSheet(
        QString("color: %1; font-size: 12px;").arg(tema::subTexto()));

    m_btn_limpar_limitless = new QPushButton(this);
    m_btn_limpar_limitless->setObjectName("danger");
    connect(m_btn_limpar_limitless, &QPushButton::clicked, this, [this]() {
        limparChave("limitless");
    });

    auto* layoutStatusLimitless = new QHBoxLayout();
    layoutStatusLimitless->addWidget(m_status_limitless);
    layoutStatusLimitless->addStretch();
    layoutStatusLimitless->addWidget(m_btn_limpar_limitless);

    layoutLimitless->addRow(QStringLiteral("API Key:"), m_campo_limitless);
    layoutLimitless->addRow(QString(), layoutStatusLimitless);

    m_lbl_limitless_nota = new QLabel(this);
    m_lbl_limitless_nota->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_limitless_nota->setWordWrap(true);
    layoutLimitless->addRow(m_lbl_limitless_nota);

    layoutPrincipal->addWidget(m_grupo_limitless);

    // --- Grupo: Aparência (F32) ---
    m_grupo_aparencia = new QGroupBox(this);
    auto* layoutAparencia = new QVBoxLayout(m_grupo_aparencia);

    m_lbl_aparencia_descricao = new QLabel(this);
    m_lbl_aparencia_descricao->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_aparencia_descricao->setWordWrap(true);
    layoutAparencia->addWidget(m_lbl_aparencia_descricao);

    m_radio_claro  = new QRadioButton(this);
    m_radio_escuro = new QRadioButton(this);
    m_radio_auto   = new QRadioButton(this);
    m_radio_claro->setObjectName("aparenciaRadioClaro");     // B1
    m_radio_escuro->setObjectName("aparenciaRadioEscuro");   // B1
    m_radio_auto->setObjectName("aparenciaRadioAuto");       // B1

    m_grupo_radio_aparencia = new QButtonGroup(this);
    m_grupo_radio_aparencia->addButton(m_radio_claro,  0);
    m_grupo_radio_aparencia->addButton(m_radio_escuro, 1);
    m_grupo_radio_aparencia->addButton(m_radio_auto,   2);

    layoutAparencia->addWidget(m_radio_claro);
    layoutAparencia->addWidget(m_radio_escuro);
    layoutAparencia->addWidget(m_radio_auto);

    connect(m_grupo_radio_aparencia, &QButtonGroup::idToggled, this, [](int id, bool checked) {
        if (!checked) return;
        using M = tema::ModoTema;
        switch (id) {
            case 0: tema::definirModo(M::Claro);  break;
            case 1: tema::definirModo(M::Escuro); break;
            case 2: tema::definirModo(M::Auto);   break;
        }
    });

    layoutPrincipal->addWidget(m_grupo_aparencia);

    // --- Grupo: Regulação Standard (F37) ---
    m_grupo_regulacao = new QGroupBox(this);
    auto* layoutRegulacao = new QFormLayout(m_grupo_regulacao);
    layoutRegulacao->setSpacing(8);

    m_lbl_regulacao_atual = new QLabel(this);
    m_campo_regulacao_atual = new QLineEdit(this);
    m_campo_regulacao_atual->setObjectName("regulacaoAtual");
    m_campo_regulacao_atual->setMaxLength(1);
    m_campo_regulacao_atual->setMaximumWidth(50);
    auto* validador = new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[A-Za-z]?$")), m_campo_regulacao_atual);
    m_campo_regulacao_atual->setValidator(validador);

    m_lbl_regulacao_anteriores = new QLabel(this);
    m_spin_regulacao_anteriores = new QSpinBox(this);
    m_spin_regulacao_anteriores->setObjectName("regulacaoAnteriores");
    m_spin_regulacao_anteriores->setRange(0, 25);
    m_spin_regulacao_anteriores->setMaximumWidth(80);

    m_lbl_regulacao_janela = new QLabel(this);
    m_campo_regulacao_janela = new QLineEdit(this);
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

    recalcular_e_persistir();  // estado inicial do readonly

    layoutPrincipal->addWidget(m_grupo_regulacao);

    // --- Grupo: Idioma (F31) ---
    m_grupo_idioma = new QGroupBox(this);
    auto* layoutIdioma = new QFormLayout(m_grupo_idioma);
    layoutIdioma->setSpacing(8);

    m_lbl_idioma = new QLabel(this);
    m_combo_idioma = new QComboBox(this);
    m_combo_idioma->setObjectName("idiomaCombo");
    {
        const QString sys_resolvido =
            apresentacao::idioma::resolverLocale(
                QString(apresentacao::idioma::VALOR_AUTO));
        m_combo_idioma->addItem(
            tr("Auto — %1").arg(apresentacao::idioma::nomeAmigavel(sys_resolvido)),
            QString(apresentacao::idioma::VALOR_AUTO));
        for (const QString& loc : apresentacao::idioma::localesSuportados()) {
            m_combo_idioma->addItem(
                apresentacao::idioma::nomeAmigavel(loc), loc);
        }
        QSettings s;
        const QString atual =
            s.value(cfg::IDIOMA, QString(apresentacao::idioma::VALOR_AUTO))
             .toString();
        const int idx = m_combo_idioma->findData(atual);
        m_combo_idioma->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    layoutIdioma->addRow(m_lbl_idioma, m_combo_idioma);
    layoutPrincipal->addWidget(m_grupo_idioma);

    // --- Botões ---
    m_btn_salvar = new QPushButton(this);
    m_btn_salvar->setObjectName("primary");
    connect(m_btn_salvar, &QPushButton::clicked, this, &DialogoConfiguracoes::salvar);

    m_btn_cancelar = new QPushButton(this);
    connect(m_btn_cancelar, &QPushButton::clicked, this, &QDialog::reject);

    auto* layoutBotoes = new QHBoxLayout();
    layoutBotoes->addStretch();
    layoutBotoes->addWidget(m_btn_cancelar);
    layoutBotoes->addWidget(m_btn_salvar);
    layoutPrincipal->addLayout(layoutBotoes);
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

    m_btn_salvar->setText(  tr("Salvar configurações"));
    m_btn_cancelar->setText(tr("Cancelar"));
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

void DialogoConfiguracoes::salvar()
{
    const QString chave = m_campo_limitless->text().trimmed();

    if (!chave.isEmpty()) {
        if (m_chaves.salvarChave("limitless", chave)) {
            m_campo_limitless->clear();
            m_campo_limitless->setPlaceholderText(tr("Chave salva (oculta por segurança)"));
            m_status_limitless->setText(tr("Chave configurada"));
            m_status_limitless->setStyleSheet(
                QString("color: %1; font-size: 12px;").arg(tema::positivo()));
            QMessageBox::information(this, tr("Salvo"),
                tr("Chave da API Limitless TCG salva com criptografia AES-256."));
        } else {
            QMessageBox::warning(this, tr("Erro"),
                tr("Falha ao salvar a chave no banco de dados."));
        }
    }

    if (verificarTrocaIdioma()) return;
    accept();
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

void DialogoConfiguracoes::reject()
{
    QDialog::reject();
}

void DialogoConfiguracoes::closeEvent(QCloseEvent* e)
{
    QDialog::closeEvent(e);
}

void DialogoConfiguracoes::aplicar()
{
    // Placeholder — implementação completa na Task F40
}

void DialogoConfiguracoes::restaurarPadroes()
{
    // Placeholder — implementação completa na Task F40
}

QWidget* DialogoConfiguracoes::criarPaginaApis()      { return nullptr; }
QWidget* DialogoConfiguracoes::criarPaginaAparencia() { return nullptr; }
QWidget* DialogoConfiguracoes::criarPaginaRegulacao() { return nullptr; }
QWidget* DialogoConfiguracoes::criarPaginaIdioma()    { return nullptr; }
QWidget* DialogoConfiguracoes::criarPaginaStub(const QString&) { return nullptr; }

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
}

void DialogoConfiguracoes::atualizarBadges() {
    // Apenas placeholder por ora — implementação completa na Task 7
}

} // namespace apresentacao
