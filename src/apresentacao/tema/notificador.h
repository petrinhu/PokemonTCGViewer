#pragma once

#include "apresentacao/tema/tema.h"

#include <QObject>

namespace tema {

// Singleton QObject que emite modoMudou(ModoTema) cada vez que tema::definirModo
// efetivamente troca o modo (idempotência: sem-op se modo == g_modo).
//
// Consumidores: header (#themeBtn) e DialogoConfiguracoes — ambos só atualizam
// o estado visual ao receber o sinal, NUNCA chamam definirModo de volta.
class Notificador : public QObject {
    Q_OBJECT
public:
    static Notificador& instancia();

signals:
    void modoMudou(ModoTema novo);

private:
    Notificador() = default;
};

// Atalho para uso direto.
Notificador& notificador();

} // namespace tema
