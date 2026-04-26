#include "idioma.h"

#include "chaves_settings.h"

#include <QLocale>
#include <QMap>
#include <QSettings>

namespace apresentacao::idioma {

QStringList localesSuportados()
{
    return { QStringLiteral("pt_BR"),
             QStringLiteral("en"),
             QStringLiteral("ja_JP"),
             QStringLiteral("de_DE"),
             QStringLiteral("fr_FR"),
             QStringLiteral("es_419"),
             QStringLiteral("es_ES") };
}

bool localeSuportado(const QString& locale)
{
    return localesSuportados().contains(locale);
}

QString resolverLocale(const QString& cfg_value)
{
    if (cfg_value.isEmpty() || cfg_value == QLatin1String(VALOR_AUTO)) {
        const QString sys = QLocale::system().name();
        if (localeSuportado(sys)) return sys;
        // Fallback inteligente: tenta family (es_MX → es_419)
        if (sys.startsWith(QStringLiteral("es"))) return QStringLiteral("es_419");
        return QStringLiteral("pt_BR");
    }
    if (localeSuportado(cfg_value)) return cfg_value;
    return QStringLiteral("pt_BR");  // fallback se cfg corrompida
}

QString nomeAmigavel(const QString& locale)
{
    static const QMap<QString, QString> NOMES = {
        { QStringLiteral("pt_BR"),  QStringLiteral("Português (Brasil)") },
        { QStringLiteral("en"),     QStringLiteral("English (International)") },
        { QStringLiteral("ja_JP"),  QStringLiteral("日本語") },
        { QStringLiteral("de_DE"),  QStringLiteral("Deutsch") },
        { QStringLiteral("fr_FR"),  QStringLiteral("Français") },
        { QStringLiteral("es_419"), QStringLiteral("Español (Latinoamérica)") },
        { QStringLiteral("es_ES"),  QStringLiteral("Español (España)") },
    };
    return NOMES.value(locale, locale);
}

QString resolvidoDoSettings()
{
    QSettings s;
    return resolverLocale(s.value(::cfg::IDIOMA, QString(VALOR_AUTO)).toString());
}

}  // namespace apresentacao::idioma
