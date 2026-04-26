#pragma once

#include <QDialog>

namespace apresentacao {

// F31 (warning γ): dialog one-shot mostrado no 1º boot do app em
// locale ≠ pt-br. Avisa que tradução é automática e lista canais de
// contato (email + Codeberg) para reporte de erros, instruindo
// reportes em pt-br ou en-INTL.
class DialogoAvisoTraducao : public QDialog {
    Q_OBJECT
public:
    DialogoAvisoTraducao(const QString& locale_amigavel, QWidget* parent = nullptr);
};

}  // namespace apresentacao
