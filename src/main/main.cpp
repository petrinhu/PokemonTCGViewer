#include "apresentacao/janelas/janela_principal.h"
#include "apresentacao/configuracoes/idioma.h"
#include "apresentacao/tema/tema.h"

#include <QApplication>
#include <QIcon>
#include <QSize>
#include <QTranslator>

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

    // F31: resolver locale via helper (cfg "auto" → QLocale::system, com
    // fallback inteligente p/ family de espanhol e pt_BR como último).
    {
        const QString locale = apresentacao::idioma::resolvidoDoSettings();
        static QTranslator translator;
        if (translator.load(QStringLiteral(":/i18n/ptcgv_") + locale)) {
            app.installTranslator(&translator);
        }
    }

    tema::aplicar();

    apresentacao::JanelaPrincipal janela;
    janela.show();

    return app.exec();
}
