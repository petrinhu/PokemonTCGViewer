#pragma once

#include <QString>
#include <QStringList>

// F31: helpers de resolução de idioma. cfg::IDIOMA pode conter "auto"
// (ou string vazia, default no 1º launch) — esse helper resolve para
// o locale BCP-47 efetivo via QLocale::system().
namespace apresentacao::idioma {

inline constexpr auto VALOR_AUTO = "auto";

// Lista canônica de locales suportados pelo app (.qm embutidos).
QStringList localesSuportados();

// True se o locale é um dos suportados (não "auto").
bool localeSuportado(const QString& locale);

// Se cfg_value == "auto"/""/inválido → retorna locale do sistema (se
// suportado) ou "pt_BR" (fallback). Senão retorna cfg_value.
QString resolverLocale(const QString& cfg_value);

// Nome amigável do locale para exibir em UI (combo, tooltip).
// Ex.: "pt_BR" → "Português (Brasil)", "ja_JP" → "日本語".
QString nomeAmigavel(const QString& locale);

// Lê QSettings(cfg::IDIOMA), resolve para locale efetivo.
QString resolvidoDoSettings();

}  // namespace apresentacao::idioma
