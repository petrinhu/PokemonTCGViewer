#pragma once

#include <QString>

namespace dominio {

struct CriteriosBusca;

namespace lucene_builder {

// Compõe expressão Lucene para a API pokemontcg.io a partir de
// CriteriosBusca. Função pura, headless-testável.
//
// Retorna string vazia quando os critérios são vazios. Cada campo
// suportado vira uma cláusula AND; valores múltiplos no mesmo campo
// viram OR entre parênteses (`(types:Fire OR types:Water)`).
[[nodiscard]] QString montar(const CriteriosBusca& criterios);

} // namespace lucene_builder
} // namespace dominio
