#pragma once

#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QDialog>
#include <QLineEdit>
#include <QLabel>

namespace apresentacao {

// Diálogo de configurações de APIs.
// Salva chaves criptografadas via GerenciadorChaves.
class DialogoConfiguracoes : public QDialog {
    Q_OBJECT
public:
    explicit DialogoConfiguracoes(
        dominio::IGerenciadorChaves& chaves,
        QWidget* parent = nullptr
    );

private slots:
    void salvar();
    void limparChave(const QString& id_servico);

private:
    void configurarLayout();
    void carregarChavesSalvas();

    dominio::IGerenciadorChaves& m_chaves;

    // Limitless TCG
    QLineEdit* m_campo_limitless{nullptr};
    QLabel*    m_status_limitless{nullptr};
};

} // namespace apresentacao
