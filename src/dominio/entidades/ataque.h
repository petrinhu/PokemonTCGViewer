#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

struct Ataque {
    QStringList custo;
    int         custo_convertido{0};
    QString     nome;
    QString     descricao;
    QString     dano;
};

} // namespace dominio
