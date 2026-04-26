#include "apresentacao/janelas/janela_principal.h"
#include "apresentacao/tema/tema.h"

#include <QApplication>
#include <QIcon>
#include <QSize>

namespace {

QIcon carregarIconeAplicacao()
{
    QIcon icone;
    constexpr int TAMANHOS[] = {16, 22, 24, 32, 48, 64, 128, 256, 512};
    for (int sz : TAMANHOS) {
        icone.addFile(QStringLiteral(":/app/icon_%1.png").arg(sz), QSize(sz, sz));
    }
    return icone;
}

}  // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("PokemonTCGViewer");
    app.setOrganizationName("ptcgviewer");
    app.setDesktopFileName(QStringLiteral("PokemonTCGViewer"));
    app.setWindowIcon(carregarIconeAplicacao());

    tema::aplicar();

    apresentacao::JanelaPrincipal janela;
    janela.show();

    return app.exec();
}
