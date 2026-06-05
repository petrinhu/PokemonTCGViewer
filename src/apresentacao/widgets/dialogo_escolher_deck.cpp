#include "dialogo_escolher_deck.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QLabel>
#include <QUuid>
#include <QDateTime>

#include <numeric>

namespace apresentacao {

DialogoEscolherDeck::DialogoEscolherDeck(
    std::shared_ptr<dominio::IRepositorioDecks> repo,
    QWidget* parent)
    : QDialog(parent)
    , m_repo(std::move(repo))
{
    setWindowTitle(tr("Escolher deck"));
    setMinimumWidth(380);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(8);
    layout->setContentsMargins(12, 12, 12, 12);

    // Botão "+ Novo deck" no topo
    auto* btn_novo = new QPushButton(tr("+ Novo deck"), this);
    btn_novo->setObjectName("primary");
    // F42 D4: Ctrl+N contextual dentro do diálogo (mesmo canônico do AbaDecks).
    btn_novo->setShortcut(QKeySequence::New);
    btn_novo->setAutoDefault(false);  // não deve disparar com Enter (Enter = OK)
    btn_novo->setToolTip(tr("Criar novo deck — Ctrl+N"));
    connect(btn_novo, &QPushButton::clicked, this, &DialogoEscolherDeck::aoClicarNovoDeck);
    layout->addWidget(btn_novo);

    // Label de instrução
    auto* lbl = new QLabel(tr("Ou selecione um deck existente:"), this);
    lbl->setStyleSheet("font-size: 12px;");
    layout->addWidget(lbl);

    // Lista de decks
    m_lista = new QListWidget(this);
    m_lista->setAlternatingRowColors(true);
    layout->addWidget(m_lista, 1);

    // Botões OK / Cancelar — custom (em vez de QDialogButtonBox que usa
    // textos do tradutor nativo Qt, nem sempre disponível no sistema).
    auto* linha_botoes = new QHBoxLayout();
    linha_botoes->addStretch();
    auto* btn_cancelar = new QPushButton(tr("Cancelar"), this);
    auto* btn_ok = new QPushButton(tr("OK"), this);
    btn_ok->setObjectName("primary");
    btn_ok->setDefault(true);
    btn_ok->setAutoDefault(true);
    btn_cancelar->setAutoDefault(false);
    linha_botoes->addWidget(btn_cancelar);
    linha_botoes->addWidget(btn_ok);
    layout->addLayout(linha_botoes);
    connect(btn_ok, &QPushButton::clicked, this, &DialogoEscolherDeck::aoConfirmar);
    connect(btn_cancelar, &QPushButton::clicked, this, &QDialog::reject);

    recarregarLista();
}

void DialogoEscolherDeck::recarregarLista()
{
    m_lista->clear();
    const auto decks = m_repo->listar();
    for (const auto& deck : decks) {
        const int total = std::accumulate(deck.itens.begin(), deck.itens.end(), 0,
            [](int acc, const dominio::DeckItem& item) { return acc + item.quantidade; });

        auto* item = new QListWidgetItem(
            QString("%1  (%2 cartas)").arg(deck.nome).arg(total));
        item->setData(Qt::UserRole, deck.id);
        m_lista->addItem(item);
    }
    if (m_lista->count() > 0)
        m_lista->setCurrentRow(0);
}

void DialogoEscolherDeck::aoClicarNovoDeck()
{
    bool ok = false;
    const QString nome = QInputDialog::getText(
        this, "Novo deck", "Nome do deck:", QLineEdit::Normal, {}, &ok);
    if (!ok || nome.trimmed().isEmpty())
        return;

    dominio::Deck novo;
    novo.id          = QUuid::createUuid().toString(QUuid::WithoutBraces);
    novo.nome        = nome.trimmed();
    novo.criado_em   = QDateTime::currentMSecsSinceEpoch();
    novo.atualizado_em = novo.criado_em;

    m_repo->criar(novo);
    recarregarLista();

    // Selecionar o deck recém-criado
    for (int i = 0; i < m_lista->count(); ++i) {
        if (m_lista->item(i)->data(Qt::UserRole).toString() == novo.id) {
            m_lista->setCurrentRow(i);
            break;
        }
    }
}

void DialogoEscolherDeck::aoConfirmar()
{
    QListWidgetItem* item = m_lista->currentItem();
    if (!item) {
        QMessageBox::warning(this, tr("Seleção vazia"),
            tr("Selecione um deck ou crie um novo antes de confirmar."));
        return;
    }
    m_deck_id_escolhido = item->data(Qt::UserRole).toString();
    accept();
}

} // namespace apresentacao
