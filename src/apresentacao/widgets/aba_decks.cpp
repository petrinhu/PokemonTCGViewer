#include "aba_decks.h"

#include "apresentacao/animacoes/menu_animavel.h"
#include "apresentacao/animacoes/animacao_hover.h"
#include "servico/servico_deckbuilder.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidgetItem>
#include <QInputDialog>
#include <QMessageBox>
#include <QCoreApplication>
#include <QUuid>
#include <QDateTime>
#include <QMenu>
#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QShowEvent>

namespace apresentacao {

namespace {
// Retorna lista de violações ou vazia. Usado para alertar o usuário no import.
QStringList descreverViolacoes(const dominio::Deck& deck) {
    servico::ServicoDeckbuilder val;
    const auto e = val.validar(deck);
    QStringList out;
    if (!e.nomes_acima_limite.isEmpty()) {
        out << QString("Limite de 4 cartas por nome violado: %1")
                  .arg(e.nomes_acima_limite.join(", "));
    }
    if (e.violou_limite_ace_spec) {
        out << QStringLiteral("Mais de 1 carta ACE SPEC no deck.");
    }
    return out;
}

// Retorna true se o usuário confirmou (ou não havia violações). Retorna false
// se o usuário cancelou. Mostra um aviso modal listando as violações.
bool confirmarImportComViolacoes(QWidget* parent, const dominio::Deck& deck) {
    const QStringList viols = descreverViolacoes(deck);
    if (viols.isEmpty()) return true;
    const QString msg =
        QCoreApplication::translate("AbaDecks", "O deck importado tem regras violadas:\n\n• ")
      + viols.join(QStringLiteral("\n• "))
      + QCoreApplication::translate("AbaDecks", "\n\nDeseja salvar mesmo assim?");
    const auto resp = QMessageBox::question(parent,
        QCoreApplication::translate("AbaDecks", "Deck com violações"),
        msg, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return resp == QMessageBox::Yes;
}
} // anon

AbaDecks::AbaDecks(
    std::shared_ptr<dominio::IRepositorioDecks>    repo,
    std::shared_ptr<dominio::ISerializadorPtcgl>   serializador,
    std::shared_ptr<dominio::IImportadorLimitless> importador,
    QWidget* parent)
    : QWidget(parent)
    , m_repo(std::move(repo))
    , m_serializador(std::move(serializador))
    , m_importador(std::move(importador))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* topo = new QHBoxLayout();
    m_btn_novo = new QPushButton(tr("+ Novo deck"), this);
    m_btn_novo->setObjectName("primary");
    // F42 B1: Ctrl+N canônico para criar novo deck.
    m_btn_novo->setShortcut(QKeySequence::New);
    m_btn_novo->setToolTip(tr("Criar novo deck — Ctrl+N"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_novo);
    m_btn_importar = new QPushButton(tr("Importar texto"), this);
    m_btn_deletar  = new QPushButton(tr("Deletar"), this);
    m_btn_deletar->setEnabled(false);
    topo->addWidget(m_btn_novo);
    topo->addWidget(m_btn_importar);
    topo->addWidget(m_btn_deletar);
    topo->addStretch();
    root->addLayout(topo);

    m_lista = new QListWidget(this);
    m_lista->setContextMenuPolicy(Qt::CustomContextMenu);
    root->addWidget(m_lista);

    connect(m_btn_novo, &QPushButton::clicked, this, &AbaDecks::simularNovoDeck);
    connect(m_lista, &QListWidget::customContextMenuRequested,
            this, &AbaDecks::mostrarMenuContexto);
    connect(m_btn_importar, &QPushButton::clicked, this, &AbaDecks::importarTexto);
    connect(m_btn_deletar, &QPushButton::clicked, this, &AbaDecks::aoClicarBotaoDeletar);
    connect(m_lista, &QListWidget::itemSelectionChanged, this, [this]() {
        m_btn_deletar->setEnabled(m_lista->currentItem() != nullptr);
    });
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
        auto* item = new QListWidgetItem(
            tr("%1   (%2 cards)", "lista de decks: nome + total")
                .arg(d.nome).arg(total));
        item->setData(Qt::UserRole, d.id);
        m_lista->addItem(item);
    }
}

int AbaDecks::tamanhoLista() const {
    return m_lista ? m_lista->count() : 0;
}

QString AbaDecks::deckSelecionado() const {
    if (!m_lista) return {};
    auto* item = m_lista->currentItem();
    if (!item) return {};
    return item->data(Qt::UserRole).toString();
}

void AbaDecks::simularSelecionar(const QString& deck_id) {
    for (int i = 0; i < m_lista->count(); ++i) {
        if (m_lista->item(i)->data(Qt::UserRole).toString() == deck_id) {
            m_lista->setCurrentRow(i);
            return;
        }
    }
}

void AbaDecks::simularClicarBotaoDeletar() {
    auto* item = m_lista->currentItem();
    if (!item) return;
    deletarDeckSemConfirmacao(item->data(Qt::UserRole).toString());
}

void AbaDecks::aoClicarBotaoDeletar() {
    auto* item = m_lista->currentItem();
    if (!item) return;
    deletarDeck(item->data(Qt::UserRole).toString());
}

void AbaDecks::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    recarregar();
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
        this, "Importar deck", "Cole texto PTCGL ou URL/ID do Limitless:", "", &ok);
    if (!ok || texto.isEmpty()) return;
    if (texto.size() > 64 * 1024) {   // AUD-SEC-7: limita o paste (deck poisoning / parse-DoS)
        QMessageBox::warning(this, tr("Importar deck"),
            tr("O texto colado é grande demais (máximo 64 KB)."));
        return;
    }

    static const QRegularExpression reUrlOuId(
        QStringLiteral(R"RE(^(?:https?://(?:www\.)?limitlesstcg\.com/decks/list/)?(\d+)\s*$)RE"));
    if (m_importador && reUrlOuId.match(texto.trimmed()).hasMatch()) {
        m_importador->importar(texto.trimmed(),
            [this](dominio::ResultadoParsePtcgl r) {
                if (auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r)) {
                    QMessageBox::warning(this, tr("Erro de import"),
                        tr("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
                    return;
                }
                auto d = std::get<dominio::Deck>(r);
                if (!confirmarImportComViolacoes(this, d)) return;
                d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
                d.criado_em     = QDateTime::currentMSecsSinceEpoch();
                d.atualizado_em = d.criado_em;
                m_repo->criar(d);
                recarregar();
                emit abrirDeck(d.id);
            });
        return;
    }

    // PTCGL plain text — caminho original
    const auto r = m_serializador->parsear(texto);
    if (auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r)) {
        QMessageBox::warning(this, tr("Erro de import"),
            tr("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
        return;
    }
    auto d = std::get<dominio::Deck>(r);
    if (!confirmarImportComViolacoes(this, d)) return;
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    m_repo->criar(d);
    recarregar();
    emit abrirDeck(d.id);
}

void AbaDecks::mostrarMenuContexto(const QPoint& pos) {
    auto* item = m_lista->itemAt(pos);
    if (!item) return;
    const QString id = item->data(Qt::UserRole).toString();
    if (id.isEmpty()) return;

    apresentacao::animacoes::MenuAnimavel menu(this);
    auto* aDuplicar = menu.addAction(tr("Duplicar"));
    auto* aExportar = menu.addAction(tr("Exportar"));
    menu.addSeparator();
    auto* aDeletar  = menu.addAction(tr("Deletar"));

    connect(aDuplicar, &QAction::triggered, this, [this, id]() { duplicarDeck(id); });
    connect(aExportar, &QAction::triggered, this, [this, id]() { exportarDeck(id); });
    connect(aDeletar,  &QAction::triggered, this, [this, id]() { deletarDeck(id); });

    menu.exec(m_lista->mapToGlobal(pos));
}

void AbaDecks::duplicarDeck(const QString& deck_id) {
    auto original = m_repo->buscar(deck_id);
    if (!original) return;
    dominio::Deck copia = *original;
    copia.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copia.nome          = original->nome + " (cópia)";
    copia.criado_em     = QDateTime::currentMSecsSinceEpoch();
    copia.atualizado_em = copia.criado_em;
    m_repo->criar(copia);
    recarregar();
}

void AbaDecks::deletarDeck(const QString& deck_id) {
    auto d = m_repo->buscar(deck_id);
    if (!d) return;
    const auto resp = QMessageBox::question(this, tr("Deletar deck"),
        tr("Tem certeza que quer deletar o deck \"%1\"?").arg(d->nome),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (resp != QMessageBox::Yes) return;
    deletarDeckSemConfirmacao(deck_id);
}

void AbaDecks::deletarDeckSemConfirmacao(const QString& deck_id) {
    m_repo->deletar(deck_id);
    recarregar();
}

// Copia o texto para a área de transferência sem mostrar diálogo de confirmação.
// Usado tanto pelos testes quanto como base de exportarDeck.
void AbaDecks::exportarDeckParaClipboard(const QString& deck_id) {
    auto d = m_repo->buscar(deck_id);
    if (!d) return;
    const QString texto = m_serializador->emitir(*d);
    QGuiApplication::clipboard()->setText(texto);
}

void AbaDecks::exportarDeck(const QString& deck_id) {
    auto d = m_repo->buscar(deck_id);
    if (!d) return;
    exportarDeckParaClipboard(deck_id);
    QMessageBox::information(this, tr("Exportado"),
        tr("Lista do deck \"%1\" copiada para a área de transferência.").arg(d->nome));
}

} // namespace apresentacao
