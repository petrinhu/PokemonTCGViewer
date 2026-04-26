#include "dialogo_resultado_validacao.h"

#include "apresentacao/tema/tema.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace apresentacao {

DialogoResultadoValidacao::DialogoResultadoValidacao(
    const dominio::Deck& deck,
    const dominio::EstadoValidacao& estado,
    QWidget* parent)
    : QDialog(parent),
      m_deck_id(deck.id),
      m_deck_nome(deck.nome),
      m_valido(estado.valido)
{
    setWindowTitle(tr("Validação de deck — %1").arg(deck.nome));
    setMinimumWidth(520);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(12);

    // Cabeçalho com nome do deck e status geral
    auto* titulo = new QLabel(QStringLiteral("<h2>%1</h2>").arg(deck.nome.toHtmlEscaped()), this);
    root->addWidget(titulo);

    const QString cor_status = estado.valido ? tema::positivo() : tema::negativo();
    const QString rotulo_status = estado.valido
        ? tr("✓ Deck válido — pronto para uso")
        : tr("⚠ Deck inválido — verifique os itens abaixo");
    auto* status = new QLabel(QStringLiteral(
        "<p style='color:%1; font-size:14px; font-weight:bold;'>%2</p>")
            .arg(cor_status, rotulo_status), this);
    root->addWidget(status);

    // Checklist visual
    const int alvo = deck.tamanho_alvo;
    const bool ok_total = estado.completo;
    root->addWidget(criarItem(
        ok_total,
        tr("Total de cartas: %1 / %2 cartas (alvo)")
            .arg(estado.total).arg(alvo)));

    const bool ok_limite = estado.items_acima_limite.isEmpty();
    QString descr_limite;
    if (ok_limite) {
        descr_limite = tr("Limite de 4 cópias por nome canônico respeitado");
    } else {
        descr_limite = tr("Cartas excedendo o limite de 4: %1")
            .arg(estado.nomes_acima_limite.join(QStringLiteral(", ")));
    }
    root->addWidget(criarItem(ok_limite, descr_limite));

    const bool ok_ace = !estado.violou_limite_ace_spec;
    root->addWidget(criarItem(
        ok_ace,
        ok_ace ? tr("ACE SPEC: máximo 1 carta respeitado")
               : tr("ACE SPEC: limite de 1 carta excedido")));

    root->addStretch();

    // Botões — ações
    auto* layout_botoes = new QHBoxLayout();
    layout_botoes->setSpacing(8);

    m_btn_exportar = new QPushButton(tr("📄 Exportar PDF"), this);
    m_btn_exportar->setObjectName("primary");
    m_btn_exportar->setEnabled(estado.valido);
    m_btn_exportar->setToolTip(estado.valido
        ? tr("Salvar PDF do deck")
        : tr("Disponível apenas para decks válidos"));
    connect(m_btn_exportar, &QPushButton::clicked, this, [this]() {
        emit exportarSolicitado(m_deck_id);
        accept();
    });

    m_btn_editar = new QPushButton(tr("✏ Editar deck"), this);
    m_btn_editar->setObjectName("primary");
    m_btn_editar->setToolTip(estado.valido
        ? tr("Abrir deck no Deckbuilder")
        : tr("Abrir deck no Deckbuilder para corrigir os problemas"));
    connect(m_btn_editar, &QPushButton::clicked, this, [this]() {
        emit editarSolicitado(m_deck_id);
        accept();
    });

    m_btn_deletar = new QPushButton(tr("🗑 Deletar deck"), this);
    m_btn_deletar->setObjectName("danger");
    m_btn_deletar->setToolTip(tr("Excluir o deck permanentemente"));
    connect(m_btn_deletar, &QPushButton::clicked, this,
            &DialogoResultadoValidacao::confirmarDelete);

    m_btn_fechar = new QPushButton(tr("Fechar"), this);
    // F42: Esc fecha (default QDialog::reject) e Enter ativa o default.
    // Editar é a ação afirmativa primária (corrige problemas) — tem default.
    m_btn_editar->setDefault(true);
    m_btn_editar->setAutoDefault(true);
    m_btn_exportar->setAutoDefault(false);
    m_btn_deletar->setAutoDefault(false);
    m_btn_fechar->setAutoDefault(false);
    connect(m_btn_fechar, &QPushButton::clicked, this, &QDialog::reject);

    layout_botoes->addWidget(m_btn_exportar);
    layout_botoes->addWidget(m_btn_editar);
    layout_botoes->addStretch();
    layout_botoes->addWidget(m_btn_deletar);
    layout_botoes->addWidget(m_btn_fechar);
    root->addLayout(layout_botoes);
}

QLabel* DialogoResultadoValidacao::criarItem(bool ok, const QString& descricao)
{
    const QString cor = ok ? tema::positivo() : tema::negativo();
    const QString simbolo = ok ? QStringLiteral("✓") : QStringLiteral("✗");
    auto* lbl = new QLabel(QStringLiteral(
        "<span style='color:%1; font-size:18px; font-weight:bold;'>%2</span> "
        "<span style='font-size:13px;'>%3</span>")
            .arg(cor, simbolo, descricao.toHtmlEscaped()), this);
    lbl->setTextFormat(Qt::RichText);
    return lbl;
}

void DialogoResultadoValidacao::confirmarDelete()
{
    const auto resp = QMessageBox::warning(this,
        tr("Deletar deck?"),
        tr("Tem certeza que deseja deletar o deck \"%1\"?\n\n"
           "Esta ação NÃO pode ser desfeita.").arg(m_deck_nome),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (resp != QMessageBox::Yes) return;
    emit deletarSolicitado(m_deck_id);
    accept();
}

}  // namespace apresentacao
