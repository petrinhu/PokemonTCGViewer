#include "aba_decks.h"

#include "apresentacao/animacoes/menu_animavel.h"
#include "apresentacao/animacoes/animacao_hover.h"
#include "apresentacao/configuracoes/chaves_settings.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "servico/servico_deckbuilder.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QStandardItemModel>
#include <QIcon>
#include <QPixmap>
#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>
#include <QUuid>
#include <QDateTime>
#include <QMenu>
#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QItemSelectionModel>
#include <QRegularExpression>
#include <QSize>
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
        QStringLiteral("O deck importado tem regras violadas:\n\n• ")
      + viols.join(QStringLiteral("\n• "))
      + QStringLiteral("\n\nDeseja salvar mesmo assim?");
    const auto resp = QMessageBox::question(parent, QStringLiteral("Deck com violações"),
        msg, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return resp == QMessageBox::Yes;
}
} // anon

AbaDecks::AbaDecks(
    std::shared_ptr<dominio::IRepositorioDecks>    repo,
    std::shared_ptr<dominio::ISerializadorPtcgl>   serializador,
    std::shared_ptr<dominio::IImportadorLimitless> importador,
    dominio::IGerenciadorCache*                    cache,
    QWidget* parent)
    : QWidget(parent)
    , m_repo(std::move(repo))
    , m_serializador(std::move(serializador))
    , m_importador(std::move(importador))
    , m_cache(cache)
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

    auto* btn_toggle = new QPushButton(QStringLiteral("⊞"), this);
    btn_toggle->setObjectName("btnToggleModo");
    btn_toggle->setFixedWidth(32);
    btn_toggle->setToolTip(tr("Alternar entre lista e grade"));
    topo->addWidget(btn_toggle);
    connect(btn_toggle, &QPushButton::clicked, this, &AbaDecks::simularAlternarModo);

    topo->addStretch();
    root->addLayout(topo);

    m_modelo = new QStandardItemModel(this);
    m_lista  = new QListView(this);
    m_lista->setModel(m_modelo);
    m_lista->setContextMenuPolicy(Qt::CustomContextMenu);
    m_lista->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lista->setSelectionMode(QAbstractItemView::SingleSelection);
    {
        QSettings s;
        m_modo_visualizacao = s.value(cfg::DECKS_VISUALIZACAO,
                                      QStringLiteral("lista")).toString();
    }
    aplicarModo(m_modo_visualizacao);
    root->addWidget(m_lista);

    connect(m_btn_novo, &QPushButton::clicked, this, &AbaDecks::simularNovoDeck);
    connect(m_lista, &QListView::customContextMenuRequested,
            this, &AbaDecks::mostrarMenuContexto);
    connect(m_lista->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, [this]() {
        m_btn_deletar->setEnabled(m_lista->currentIndex().isValid());
    });
    connect(m_lista, &QListView::doubleClicked, this, [this](const QModelIndex& idx) {
        emit abrirDeck(idx.data(Qt::UserRole).toString());
    });
    connect(m_btn_importar, &QPushButton::clicked, this, &AbaDecks::importarTexto);
    connect(m_btn_deletar, &QPushButton::clicked, this, &AbaDecks::aoClicarBotaoDeletar);

    recarregar();
}

void AbaDecks::recarregar() {
    m_modelo->clear();
    for (const auto& d : m_repo->listar()) {
        int total = 0;
        for (const auto& it : d.itens) total += it.quantidade;

        auto* item = new QStandardItem(
            tr("%1\n(%2 cards)", "grade de decks: nome + total")
                .arg(d.nome).arg(total));
        item->setData(d.id, Qt::UserRole);
        item->setEditable(false);

        QPixmap placeholder(120, 168);
        placeholder.fill(Qt::gray);
        item->setIcon(QIcon(placeholder));

        m_modelo->appendRow(item);
    }
}

int AbaDecks::tamanhoLista() const {
    return m_modelo ? m_modelo->rowCount() : 0;
}

QString AbaDecks::deckSelecionado() const {
    if (!m_lista) return {};
    const QModelIndex idx = m_lista->currentIndex();
    if (!idx.isValid()) return {};
    return idx.data(Qt::UserRole).toString();
}

void AbaDecks::simularSelecionar(const QString& deck_id) {
    if (!m_modelo || !m_lista) return;
    for (int i = 0; i < m_modelo->rowCount(); ++i) {
        const QModelIndex idx = m_modelo->index(i, 0);
        if (idx.data(Qt::UserRole).toString() == deck_id) {
            m_lista->setCurrentIndex(idx);
            return;
        }
    }
}

void AbaDecks::simularClicarBotaoDeletar() {
    if (!m_lista) return;
    const QModelIndex idx = m_lista->currentIndex();
    if (!idx.isValid()) return;
    deletarDeckSemConfirmacao(idx.data(Qt::UserRole).toString());
}

void AbaDecks::aoClicarBotaoDeletar() {
    if (!m_lista) return;
    const QModelIndex idx = m_lista->currentIndex();
    if (!idx.isValid()) return;
    deletarDeck(idx.data(Qt::UserRole).toString());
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

    static const QRegularExpression reUrlOuId(
        QStringLiteral(R"RE(^(?:https?://(?:www\.)?limitlesstcg\.com/decks/list/)?(\d+)\s*$)RE"));
    if (m_importador && reUrlOuId.match(texto.trimmed()).hasMatch()) {
        m_importador->importar(texto.trimmed(),
            [this](dominio::ResultadoParsePtcgl r) {
                if (auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r)) {
                    QMessageBox::warning(this, "Erro de import",
                        QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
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
        QMessageBox::warning(this, "Erro de import",
            QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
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
    const QModelIndex idx = m_lista->indexAt(pos);
    if (!idx.isValid()) return;
    const QString id = idx.data(Qt::UserRole).toString();
    if (id.isEmpty()) return;

    apresentacao::animacoes::MenuAnimavel menu(this);
    auto* aDuplicar = menu.addAction(tr("Duplicar"));
    auto* aExportar = menu.addAction(tr("Exportar"));
    menu.addSeparator();
    auto* aDeletar  = menu.addAction(tr("Deletar"));

    connect(aDuplicar, &QAction::triggered, this, [this, id]() { duplicarDeck(id); });
    connect(aExportar, &QAction::triggered, this, [this, id]() { exportarDeck(id); });
    connect(aDeletar,  &QAction::triggered, this, [this, id]() { deletarDeck(id); });

    menu.exec(m_lista->viewport()->mapToGlobal(pos)); // QMenu::exec — modal; não é exec() de shell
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
    const auto resp = QMessageBox::question(this, "Deletar deck",
        QString("Tem certeza que quer deletar o deck \"%1\"?").arg(d->nome),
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
    QMessageBox::information(this, "Exportado",
        QString("Lista do deck \"%1\" copiada para a área de transferência.").arg(d->nome));
}

void AbaDecks::aplicarModo(const QString& modo) {
    m_modo_visualizacao = modo;
    if (modo == QStringLiteral("grade")) {
        m_lista->setViewMode(QListView::IconMode);
        m_lista->setIconSize(QSize(120, 168));
        m_lista->setGridSize(QSize(160, 220));
        m_lista->setWordWrap(true);
        m_lista->setUniformItemSizes(true);
        m_lista->setWrapping(true);
        m_lista->setResizeMode(QListView::Adjust);
    } else {
        m_lista->setViewMode(QListView::ListMode);
        m_lista->setIconSize(QSize(32, 44));
        m_lista->setGridSize(QSize());
        m_lista->setWordWrap(false);
        m_lista->setUniformItemSizes(false);
        m_lista->setResizeMode(QListView::Fixed);
    }
}

QString AbaDecks::modoVisualizacaoAtual() const {
    return m_modo_visualizacao;
}

void AbaDecks::simularAlternarModo() {
    const QString novo = (m_modo_visualizacao == QStringLiteral("lista"))
        ? QStringLiteral("grade")
        : QStringLiteral("lista");
    QSettings s;
    s.setValue(cfg::DECKS_VISUALIZACAO, novo);
    aplicarModo(novo);
}

QString AbaDecks::selecionarIdThumbnail(const dominio::Deck& deck) const {
    if (!deck.pivots.isEmpty()) return deck.pivots.first();

    QString melhor_id;
    int melhor_qtd = 0;
    for (const auto& it : deck.itens) {
        if (it.supertipo != QStringLiteral("Pokémon")) continue;
        if (it.subtipo_basic) continue;
        if (it.quantidade > melhor_qtd) {
            melhor_qtd = it.quantidade;
            melhor_id  = it.carta_id_api;
        }
    }
    if (!melhor_id.isEmpty()) return melhor_id;
    if (!deck.itens.isEmpty()) return deck.itens.first().carta_id_api;
    return {};
}

void AbaDecks::carregarThumbnail(QStandardItem* item, const QString& carta_id_api) {
    if (!m_cache) return;
    const auto carta_opt = m_cache->recuperarCarta(carta_id_api);
    if (!carta_opt) return;
    const QString url = carta_opt->url_imagem_pequena;
    if (url.isEmpty()) return;
    const auto dados_opt = m_cache->recuperarImagem(url);
    if (!dados_opt) return;
    QPixmap px;
    if (!px.loadFromData(*dados_opt)) return;
    px = px.scaled(120, 168, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    item->setIcon(QIcon(px));
}

} // namespace apresentacao
