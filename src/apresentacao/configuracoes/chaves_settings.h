#pragma once

// Chaves centralizadas de QSettings.
// Quando F31 (i18n) entrar, adicionar aqui IDIOMA_LOCALE.
namespace cfg {

inline constexpr auto APARENCIA_MODO = "Aparencia/modo";
inline constexpr auto AJUDA_MODO = "Ajuda/modo";          // "infantil" ou "adulto" (default "adulto")
inline constexpr auto AJUDA_NO_ATUAL = "Ajuda/no_atual";  // id do nó selecionado (default "boas_vindas")

} // namespace cfg
