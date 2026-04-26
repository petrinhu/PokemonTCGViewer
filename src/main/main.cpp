#include "apresentacao/janelas/janela_principal.h"
#include "apresentacao/configuracoes/idioma.h"
#include "apresentacao/tema/tema.h"

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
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

        // Tradutor nativo Qt (cobre QDialogButtonBox, QMessageBox padrão,
        // QLineEdit context menu etc.). Carrega de QLibraryInfo se
        // disponível no sistema; instalado primeiro para que tradutor
        // do app sobrescreva strings específicas.
        static QTranslator qt_translator;
        const QString qt_dir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
        const QString qt_locale_curto = locale.left(2);  // "ja_JP" → "ja"
        if (qt_translator.load(QStringLiteral("qtbase_") + locale, qt_dir)
         || qt_translator.load(QStringLiteral("qtbase_") + qt_locale_curto, qt_dir)
         || qt_translator.load(QStringLiteral("qt_") + locale, qt_dir)
         || qt_translator.load(QStringLiteral("qt_") + qt_locale_curto, qt_dir)) {
            app.installTranslator(&qt_translator);
        }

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
