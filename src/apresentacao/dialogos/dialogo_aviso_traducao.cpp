#include "dialogo_aviso_traducao.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace apresentacao {

DialogoAvisoTraducao::DialogoAvisoTraducao(const QString& locale_amigavel,
                                           QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Tradução automática"));
    setMinimumWidth(480);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(12);

    auto* titulo = new QLabel(this);
    titulo->setText(QStringLiteral("<h3>⚠ %1</h3>")
        .arg(tr("Esta tradução foi gerada por IA")));
    root->addWidget(titulo);

    auto* corpo = new QLabel(this);
    corpo->setWordWrap(true);
    corpo->setOpenExternalLinks(true);
    corpo->setTextFormat(Qt::RichText);
    corpo->setText(tr(
        "<p>A tradução para <b>%1</b> foi gerada automaticamente "
        "por modelo de linguagem (LLM) e <b>não passou por revisão "
        "humana</b>. Pode conter erros de tom, gramática ou "
        "terminologia em casos específicos.</p>"
        "<p>Se encontrar um erro, por favor reporte por:</p>"
        "<ul>"
        "<li>📧 <a href='mailto:petrinhu@yahoo.com.br?subject=Erro de tradução'>"
        "petrinhu@yahoo.com.br</a></li>"
        "<li>🐉 <a href='https://codeberg.org/petrinhu/PokemonTCGViewer/issues/new?labels=i18n'>"
        "Codeberg Issues</a></li>"
        "</ul>"
        "<p><i>Por favor, escreva o reporte em <b>português</b> ou "
        "<b>inglês internacional</b> — são os idiomas que o "
        "mantenedor lê com fluência.</i></p>"
        "<p style='color:#7F8C8D;font-size:11px;'>Este aviso aparece "
        "apenas uma vez por idioma escolhido. Você pode revisitá-lo "
        "em qualquer momento via <i>Sobre…</i>.</p>"
    ).arg(locale_amigavel));
    root->addWidget(corpo);

    auto* botoes = new QHBoxLayout();
    botoes->addStretch();
    auto* btn_ok = new QPushButton(tr("Entendi"), this);
    btn_ok->setObjectName("primary");
    btn_ok->setDefault(true);
    botoes->addWidget(btn_ok);
    root->addLayout(botoes);

    connect(btn_ok, &QPushButton::clicked, this, &QDialog::accept);
}

}  // namespace apresentacao
