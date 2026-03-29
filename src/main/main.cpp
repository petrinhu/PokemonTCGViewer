#include "apresentacao/janelas/janela_principal.h"
#include "apresentacao/tema/tema.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("PokemonTCGViewer");
    app.setOrganizationName("ptcgviewer");

    tema::aplicar();

    apresentacao::JanelaPrincipal janela;
    janela.show();

    return app.exec();
}
