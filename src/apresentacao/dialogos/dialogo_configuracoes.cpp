#include "dialogo_configuracoes.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QApplication>
#include <QEvent>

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

    accept();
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

} // namespace apresentacao
