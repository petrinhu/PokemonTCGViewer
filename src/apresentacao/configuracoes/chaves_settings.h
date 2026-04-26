#pragma once

// Chaves centralizadas de QSettings.
// Quando F31 (i18n) entrar, adicionar aqui IDIOMA_LOCALE.
namespace cfg {

inline constexpr auto APARENCIA_MODO = "Aparencia/modo";
inline constexpr auto AJUDA_MODO = "Ajuda/modo";          // "infantil" ou "adulto" (default "adulto")
inline constexpr auto AJUDA_NO_ATUAL = "Ajuda/no_atual";  // id do nó selecionado (default "boas_vindas")
inline constexpr auto ROTACAO_ATUAL = "Regulacao/atual";        // F37: marca atual (1 letra A-Z, default "J")
inline constexpr auto ROTACAO_ANTERIORES = "Regulacao/anteriores";  // F37: marcas anteriores válidas (int, default 2)

} // namespace cfg
