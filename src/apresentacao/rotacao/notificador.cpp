#include "notificador.h"

#include "apresentacao/configuracoes/chaves_settings.h"
#include "dominio/regulacao.h"

#include <QSettings>

namespace apresentacao::rotacao {

Notificador& Notificador::instancia()
{
    static Notificador inst;
    return inst;
}

QStringList janelaAtualDoSettings()
{
    QSettings s;
    const QString atual = s.value(cfg::ROTACAO_ATUAL, QStringLiteral("J")).toString();
    const int anteriores = s.value(cfg::ROTACAO_ANTERIORES, 2).toInt();
    return dominio::regulacao::calcularJanela(atual, anteriores);
}

}  // namespace apresentacao::rotacao
