#pragma once

#include <QDialog>

namespace apresentacao {

// F31: dialog mostrado após troca de idioma. Exibe a mensagem de
// restart **na língua nova** (carrega QTranslator temporário) para
// que o usuário leia o aviso já no idioma escolhido — facilita a
// decisão de reiniciar agora ou mais tarde.
class DialogoRestartIdioma : public QDialog {
    Q_OBJECT
public:
    DialogoRestartIdioma(const QString& novo_locale, QWidget* parent = nullptr);
};

}  // namespace apresentacao
