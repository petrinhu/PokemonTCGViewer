#include "dialogo_ajuda.h"

#include <QFile>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace apresentacao {

namespace {
// Carrega um HTML de :/help/X e devolve um QTextBrowser pronto pra uso.
QTextBrowser* criarBrowserDeRecurso(const QString& caminho_recurso) {
    auto* browser = new QTextBrowser();
    browser->setOpenExternalLinks(true);
    browser->setObjectName("ajudaBrowser");
    QFile arq(caminho_recurso);
    if (arq.open(QIODevice::ReadOnly | QIODevice::Text)) {
        browser->setHtml(QString::fromUtf8(arq.readAll()));
        arq.close();
    } else {
        browser->setPlainText(
            QStringLiteral("Recurso não encontrado: %1").arg(caminho_recurso));
    }
    return browser;
}
} // anon

DialogoAjuda::DialogoAjuda(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Ajuda — Pokémon TCG Viewer"));
    setModal(false);
    resize(720, 580);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    m_abas = new QTabWidget(this);
    m_abas->setObjectName("ajudaAbas");
    m_abas->addTab(criarBrowserDeRecurso(QStringLiteral(":/help/regras_jogo.html")),
                   QStringLiteral("Regras de Jogo"));
    m_abas->addTab(criarBrowserDeRecurso(QStringLiteral(":/help/montar_deck.html")),
                   QStringLiteral("Montar Deck"));
    root->addWidget(m_abas);
}

} // namespace apresentacao
