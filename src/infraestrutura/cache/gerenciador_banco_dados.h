#pragma once

#include <QString>
#include <QSqlDatabase>

namespace infraestrutura {

class GerenciadorBancoDados {
public:
    GerenciadorBancoDados();
    ~GerenciadorBancoDados();

    bool inicializar();
    QSqlDatabase& banco();

private:
    QSqlDatabase m_banco;

    bool criarSchema();
    QString caminhoArquivoBanco() const;
};

} // namespace infraestrutura
