#pragma once

// Chaves centralizadas de QSettings.
namespace cfg {

inline constexpr auto APARENCIA_MODO = "Aparencia/modo";
inline constexpr auto AJUDA_MODO = "Ajuda/modo";          // "infantil" ou "adulto" (default "adulto")
inline constexpr auto AJUDA_NO_ATUAL = "Ajuda/no_atual";  // id do nó selecionado (default "boas_vindas")
inline constexpr auto ROTACAO_ATUAL = "Regulacao/atual";        // F37: marca atual (1 letra A-Z, default "J")
inline constexpr auto ROTACAO_ANTERIORES = "Regulacao/anteriores";  // F37: marcas anteriores válidas (int, default 2)
inline constexpr auto IDIOMA = "Idioma/locale";  // F31: BCP-47 locale code (default QLocale::system())
inline constexpr auto CONFIG_GEOMETRIA = "Configuracoes/geometria";  // F40: tamanho+posição do diálogo
inline constexpr auto DECKS_VISUALIZACAO = "Decks/visualizacao";  // F36: "lista" | "grade"

} // namespace cfg
