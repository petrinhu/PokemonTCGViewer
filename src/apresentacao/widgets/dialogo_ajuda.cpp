#include "dialogo_ajuda.h"

#include "apresentacao/configuracoes/chaves_settings.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QUrl>
#include <QLineEdit>
#include <QShortcut>
#include <QKeySequence>
#include <QRadioButton>
#include <QSettings>
#include <QSizePolicy>
#include <QSplitter>
#include <QTextBrowser>
#include <QToolBar>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace apresentacao {

DialogoAjuda::DialogoAjuda(QWidget* parent)
    : QDialog(parent),
      m_modelo()  // F31: master.json + tr() em runtime
{
    setWindowTitle(tr("Ajuda — Pokémon TCG Viewer"));
    setModal(false);
    resize(820, 600);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* tb = new QToolBar(this);
    tb->addWidget(new QLabel(tr("Modo:"), this));
    m_radio_infantil = new QRadioButton(tr("Infantil", "modo de leitura do help"), this);
    m_radio_adulto = new QRadioButton(tr("Adulto", "modo de leitura do help"), this);
    tb->addWidget(m_radio_infantil);
    tb->addWidget(m_radio_adulto);
    auto* spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);
    m_busca = new QLineEdit(this);
    m_busca->setPlaceholderText(tr("Buscar tópicos… (Ctrl+F)"));
    m_busca->setClearButtonEnabled(true);
    m_busca->setMaximumWidth(260);
    tb->addWidget(m_busca);
    root->addWidget(tb);

    // F42 D5: Ctrl+F contextual para focar o campo de busca dentro do help.
    auto* sc_focar_busca = new QShortcut(QKeySequence::Find, this);
    connect(sc_focar_busca, &QShortcut::activated, this, [this]() {
        m_busca->setFocus();
        m_busca->selectAll();
    });

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    m_arvore = new QTreeWidget(splitter);
    m_arvore->setHeaderHidden(true);
    m_arvore->setObjectName("ajudaArvore");
    m_browser = new QTextBrowser(splitter);
    // F30.3: links ajuda://nó_id navegam internamente; demais (http/https/mailto)
    // abrem em browser externo. setOpenLinks(false) desabilita auto-open;
    // o handler abaixo decide o destino.
    m_browser->setOpenLinks(false);
    m_browser->setOpenExternalLinks(false);
    m_browser->setObjectName("ajudaBrowser");
    connect(m_browser, &QTextBrowser::anchorClicked, this, [this](const QUrl& url) {
        if (url.scheme() == QStringLiteral("ajuda")) {
            const QString id = url.host().isEmpty()
                ? url.toString().mid(QStringLiteral("ajuda://").length())
                : url.host() + url.path();
            navegarParaId(id);
        } else {
            QDesktopServices::openUrl(url);
        }
    });
    splitter->addWidget(m_arvore);
    splitter->addWidget(m_browser);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    root->addWidget(splitter, 1);

    QSettings settings;
    const QString modo_salvo = settings.value(cfg::AJUDA_MODO, QStringLiteral("adulto")).toString();
    if (modo_salvo == QStringLiteral("infantil")) m_radio_infantil->setChecked(true);
    else m_radio_adulto->setChecked(true);

    if (!m_modelo.carregadoOk()) {
        m_browser->setPlainText(tr("Erro ao carregar ajuda: %1").arg(m_modelo.erro()));
        return;
    }

    reconstruirArvore();

    const QString id_salvo = settings.value(cfg::AJUDA_NO_ATUAL,
                                            QStringLiteral("boas_vindas")).toString();
    QTreeWidgetItemIterator it(m_arvore);
    while (*it) {
        if ((*it)->data(0, Qt::UserRole).toString() == id_salvo) {
            m_arvore->setCurrentItem(*it);
            break;
        }
        ++it;
    }
    carregarHtmlAtual();

    connect(m_arvore, &QTreeWidget::currentItemChanged,
            this, &DialogoAjuda::aoSelecionarNo);
    connect(m_radio_infantil, &QRadioButton::toggled,
            this, &DialogoAjuda::aoTrocarModo);
    connect(m_busca, &QLineEdit::textChanged,
            this, &DialogoAjuda::aoBuscar);
}

ModoAjuda DialogoAjuda::modoAtual() const
{
    return m_radio_infantil->isChecked() ? ModoAjuda::Infantil : ModoAjuda::Adulto;
}

void DialogoAjuda::reconstruirArvore()
{
    m_arvore->clear();
    QHash<QString, QTreeWidgetItem*> por_id;
    const auto modo = modoAtual();
    for (const auto& no : m_modelo.arvore()) {
        if (no.adulto_only && modo == ModoAjuda::Infantil) continue;
        const QString rotulo = no.icone.isEmpty() ? no.titulo
                                                  : QStringLiteral("%1 %2").arg(no.icone, no.titulo);
        QTreeWidgetItem* item = nullptr;
        if (no.pai.isEmpty()) {
            item = new QTreeWidgetItem(m_arvore, QStringList{rotulo});
        } else if (auto pai_it = por_id.find(no.pai); pai_it != por_id.end()) {
            item = new QTreeWidgetItem(*pai_it, QStringList{rotulo});
        } else {
            item = new QTreeWidgetItem(m_arvore, QStringList{rotulo});
        }
        item->setData(0, Qt::UserRole, no.id);
        por_id.insert(no.id, item);
    }
    m_arvore->expandAll();
    if (m_arvore->topLevelItemCount() > 0) {
        m_arvore->setCurrentItem(m_arvore->topLevelItem(0));
    }
}

void DialogoAjuda::aoSelecionarNo(QTreeWidgetItem* item, QTreeWidgetItem*)
{
    if (!item) return;
    carregarHtmlAtual();
}

void DialogoAjuda::carregarHtmlAtual()
{
    auto* item = m_arvore->currentItem();
    if (!item) return;
    const auto id = item->data(0, Qt::UserRole).toString();
    QSettings().setValue(cfg::AJUDA_NO_ATUAL, id);
    const auto html = m_modelo.htmlPara(id, modoAtual());
    if (html.has_value()) m_browser->setHtml(*html);
    else m_browser->setPlainText(tr("Conteúdo não encontrado para id: %1").arg(id));
}

void DialogoAjuda::navegarParaId(const QString& id)
{
    // F30.3: usado por links ajuda://nó_id no QTextBrowser. Procura o
    // item da árvore com esse id e o seleciona — carregarHtmlAtual()
    // dispara via signal de currentItemChanged.
    QTreeWidgetItemIterator it(m_arvore);
    while (*it) {
        if ((*it)->data(0, Qt::UserRole).toString() == id) {
            m_arvore->setCurrentItem(*it);
            return;
        }
        ++it;
    }
    // Se não encontrou, sinaliza no browser sem trocar de aba.
    m_browser->append(QStringLiteral(
        "<p style='color:#DA4453;'>⚠ Nó <i>%1</i> não encontrado.</p>"
    ).arg(id.toHtmlEscaped()));
}

void DialogoAjuda::aoTrocarModo()
{
    if (!sender()) return;
    QSettings().setValue(cfg::AJUDA_MODO,
                         m_radio_infantil->isChecked() ? QStringLiteral("infantil")
                                                       : QStringLiteral("adulto"));
    reconstruirArvore();
    carregarHtmlAtual();
}

void DialogoAjuda::aoBuscar(const QString& texto)
{
    aplicarFiltroBusca(texto);
}

void DialogoAjuda::aplicarFiltroBusca(const QString& texto)
{
    const QString alvo = texto.trimmed().toLower();
    for (int i = 0; i < m_arvore->topLevelItemCount(); ++i) {
        auto* raiz = m_arvore->topLevelItem(i);
        bool algum_filho_visivel = false;
        for (int j = 0; j < raiz->childCount(); ++j) {
            auto* filho = raiz->child(j);
            const bool casa = alvo.isEmpty() || filho->text(0).toLower().contains(alvo);
            filho->setHidden(!casa);
            if (casa) algum_filho_visivel = true;
        }
        const bool raiz_casa = alvo.isEmpty() || raiz->text(0).toLower().contains(alvo);
        raiz->setHidden(!(raiz_casa || algum_filho_visivel));
    }
}

}  // namespace apresentacao
