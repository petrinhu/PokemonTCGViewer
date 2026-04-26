#include "dialogo_restart_idioma.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTranslator>
#include <QVBoxLayout>

namespace apresentacao {

DialogoRestartIdioma::DialogoRestartIdioma(const QString& novo_locale,
                                           QWidget* parent)
    : QDialog(parent)
{
    // Carregar tradutor temporário do locale novo para que tr() abaixo
    // resolva na língua nova. Removido ao final do construtor para não
    // afetar o resto da app (que ainda usa a língua antiga até restart).
    QTranslator temp;
    const bool carregou =
        temp.load(QStringLiteral(":/i18n/ptcgv_") + novo_locale);
    if (carregou) qApp->installTranslator(&temp);

    setWindowTitle(tr("Reiniciar para aplicar idioma"));
    setMinimumWidth(380);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(12);

    auto* msg = new QLabel(this);
    msg->setWordWrap(true);
    msg->setText(tr("Para aplicar o novo idioma, o aplicativo precisa "
                    "ser reiniciado.\n\nReiniciar agora?"));
    root->addWidget(msg);

    auto* botoes = new QHBoxLayout();
    botoes->setSpacing(8);
    botoes->addStretch();

    auto* btn_depois = new QPushButton(tr("Mais tarde"), this);
    auto* btn_agora  = new QPushButton(tr("Reiniciar agora"), this);
    btn_agora->setObjectName("primary");
    btn_agora->setDefault(true);

    botoes->addWidget(btn_depois);
    botoes->addWidget(btn_agora);
    root->addLayout(botoes);

    connect(btn_depois, &QPushButton::clicked, this, &QDialog::reject);
    connect(btn_agora,  &QPushButton::clicked, this, &QDialog::accept);

    if (carregou) qApp->removeTranslator(&temp);
}

}  // namespace apresentacao
