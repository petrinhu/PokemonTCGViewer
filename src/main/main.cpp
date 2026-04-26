#include "apresentacao/janelas/janela_principal.h"
#include "apresentacao/configuracoes/chaves_settings.h"
#include "apresentacao/tema/tema.h"

#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QSettings>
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

    // F31: carregar tradução baseada em cfg::IDIOMA. No 1º launch, usa
    // QLocale::system().name() (ex.: "ja_JP", "de_DE"). Fallback pt_BR.
    {
        QSettings cfg;
        QString locale = cfg.value(::cfg::IDIOMA,
                                   QLocale::system().name()).toString();
        if (locale.isEmpty()) locale = QStringLiteral("pt_BR");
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
