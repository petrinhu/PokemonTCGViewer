#include "aba_decks.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidgetItem>
#include <QInputDialog>
#include <QMessageBox>
#include <QUuid>
#include <QDateTime>

namespace apresentacao {

AbaDecks::AbaDecks(
    std::shared_ptr<dominio::IRepositorioDecks> repo,
    std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
    QWidget* parent)
    : QWidget(parent), m_repo(std::move(repo)), m_serializador(std::move(serializador))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* topo = new QHBoxLayout();
    m_btn_novo = new QPushButton("+ Novo deck", this);
    m_btn_novo->setObjectName("primary");
    m_btn_importar = new QPushButton("Importar texto", this);
    topo->addWidget(m_btn_novo);
    topo->addWidget(m_btn_importar);
    topo->addStretch();
    root->addLayout(topo);

    m_lista = new QListWidget(this);
    root->addWidget(m_lista);

    connect(m_btn_novo, &QPushButton::clicked, this, &AbaDecks::simularNovoDeck);
    connect(m_btn_importar, &QPushButton::clicked, this, &AbaDecks::importarTexto);
    connect(m_lista, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) {
        emit abrirDeck(it->data(Qt::UserRole).toString());
    });

    recarregar();
}

void AbaDecks::recarregar() {
    m_lista->clear();
    for (const auto& d : m_repo->listar()) {
        int total = 0;
        for (const auto& it : d.itens) total += it.quantidade;
        auto* item = new QListWidgetItem(QString("%1   (%2 cartas)").arg(d.nome).arg(total));
        item->setData(Qt::UserRole, d.id);
        m_lista->addItem(item);
    }
}

void AbaDecks::simularNovoDeck() {
    dominio::Deck d;
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.nome          = "Deck novo";
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    m_repo->criar(d);
    recarregar();
    emit abrirDeck(d.id);
}

void AbaDecks::importarTexto() {
    bool ok = false;
    const QString texto = QInputDialog::getMultiLineText(
        this, "Importar deck PTCGL", "Cole a lista de cartas:", "", &ok);
    if (!ok || texto.isEmpty()) return;

    const auto r = m_serializador->parsear(texto);
    if (auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r)) {
        QMessageBox::warning(this, "Erro de import",
            QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
        return;
    }
    auto d = std::get<dominio::Deck>(r);
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    m_repo->criar(d);
    recarregar();
    emit abrirDeck(d.id);
}

} // namespace apresentacao
