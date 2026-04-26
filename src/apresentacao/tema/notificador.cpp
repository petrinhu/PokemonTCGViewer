#include "apresentacao/tema/notificador.h"

namespace tema {

Notificador& Notificador::instancia()
{
    static Notificador inst;
    return inst;
}

Notificador& notificador()
{
    return Notificador::instancia();
}

} // namespace tema
