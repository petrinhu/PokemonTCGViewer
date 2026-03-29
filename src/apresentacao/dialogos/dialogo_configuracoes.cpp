#include "dialogo_configuracoes.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QApplication>

namespace apresentacao {

DialogoConfiguracoes::DialogoConfiguracoes(
    infraestrutura::GerenciadorChaves& chaves,
    QWidget* parent)
    : QDialog(parent), m_chaves(chaves)
{
    setWindowTitle("Configurações — APIs");
    setMinimumWidth(500);
    configurarLayout();
    carregarChavesSalvas();
}

void DialogoConfiguracoes::configurarLayout()
{
    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setSpacing(12);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);

    // --- Grupo: APIs sem chave (informativo) ---
    auto* grupoInfo = new QGroupBox("APIs públicas (sem chave necessária)", this);
    auto* layoutInfo = new QVBoxLayout(grupoInfo);

    auto* lblTcgdex  = new QLabel("TCGdex  —  api.tcgdex.net/v2  (primária)", this);
    auto* lblScrydex = new QLabel("Scrydex  —  api.scrydex.com/pokemon/v1  (fallback)", this);
    lblTcgdex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    lblScrydex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    layoutInfo->addWidget(lblTcgdex);
    layoutInfo->addWidget(lblScrydex);
    layoutPrincipal->addWidget(grupoInfo);

    // --- Grupo: Limitless TCG ---
    auto* grupoLimitless = new QGroupBox("Limitless TCG — play.limitlesstcg.com/api", this);
    auto* layoutLimitless = new QFormLayout(grupoLimitless);
    layoutLimitless->setSpacing(8);

    m_campo_limitless = new QLineEdit(this);
    m_campo_limitless->setPlaceholderText("Cole sua API Key aqui (opcional — eleva rate limit)");
    m_campo_limitless->setEchoMode(QLineEdit::Password);

    m_status_limitless = new QLabel("Nenhuma chave salva", this);
    m_status_limitless->setStyleSheet(
        QString("color: %1; font-size: 12px;").arg(tema::subTexto()));

    auto* btnLimpar = new QPushButton("Remover chave", this);
    btnLimpar->setObjectName("danger");
    connect(btnLimpar, &QPushButton::clicked, this, [this]() {
        limparChave("limitless");
    });

    auto* layoutStatusLimitless = new QHBoxLayout();
    layoutStatusLimitless->addWidget(m_status_limitless);
    layoutStatusLimitless->addStretch();
    layoutStatusLimitless->addWidget(btnLimpar);

    layoutLimitless->addRow("API Key:", m_campo_limitless);
    layoutLimitless->addRow("", layoutStatusLimitless);

    auto* lblNota = new QLabel(
        "Sem chave: rate limit padrão — resultados de torneios disponíveis.\n"
        "Com chave aprovada: limite elevado + endpoint /decks disponível.",
        this);
    lblNota->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    lblNota->setWordWrap(true);
    layoutLimitless->addRow(lblNota);

    layoutPrincipal->addWidget(grupoLimitless);

    // --- Botões ---
    auto* btnSalvar = new QPushButton("Salvar configurações", this);
    btnSalvar->setObjectName("primary");
    connect(btnSalvar, &QPushButton::clicked, this, &DialogoConfiguracoes::salvar);

    auto* btnCancelar = new QPushButton("Cancelar", this);
    connect(btnCancelar, &QPushButton::clicked, this, &QDialog::reject);

    auto* layoutBotoes = new QHBoxLayout();
    layoutBotoes->addStretch();
    layoutBotoes->addWidget(btnCancelar);
    layoutBotoes->addWidget(btnSalvar);
    layoutPrincipal->addLayout(layoutBotoes);
}

void DialogoConfiguracoes::carregarChavesSalvas()
{
    const QString chave = m_chaves.recuperarChave("limitless");
    if (!chave.isEmpty()) {
        m_campo_limitless->setPlaceholderText("Chave salva (oculta por segurança)");
        m_status_limitless->setText("Chave configurada");
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::positivo()));
    }
}

void DialogoConfiguracoes::salvar()
{
    const QString chave = m_campo_limitless->text().trimmed();

    if (!chave.isEmpty()) {
        if (m_chaves.salvarChave("limitless", chave)) {
            m_campo_limitless->clear();
            m_campo_limitless->setPlaceholderText("Chave salva (oculta por segurança)");
            m_status_limitless->setText("Chave configurada");
            m_status_limitless->setStyleSheet(
                QString("color: %1; font-size: 12px;").arg(tema::positivo()));
            QMessageBox::information(this, "Salvo",
                "Chave da API Limitless TCG salva com criptografia AES-256.");
        } else {
            QMessageBox::warning(this, "Erro", "Falha ao salvar a chave no banco de dados.");
        }
    }

    accept();
}

void DialogoConfiguracoes::limparChave(const QString& id_servico)
{
    if (m_chaves.removerChave(id_servico)) {
        m_campo_limitless->clear();
        m_campo_limitless->setPlaceholderText("Cole sua API Key aqui (opcional)");
        m_status_limitless->setText("Nenhuma chave salva");
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::subTexto()));
        QMessageBox::information(this, "Removida", "Chave removida com sucesso.");
    }
}

} // namespace apresentacao
