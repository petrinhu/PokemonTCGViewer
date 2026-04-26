# Auditoria F30.3 — classificação dos 34 nós do Help

| ID | Tipo | Já melhorado em F30.2? | Volume atual (palavras adulto) | Volume alvo wiki | Cards extras |
| :--- | :--- | :--- | :--- | :--- | :--- |
| boas_vindas | Conceitual | Não | ~80 | ~250 | — |
| regras | Conceitual (índice) | Não | ~70 | ~200 | — |
| regras.comecar | Procedimental | Não | ~120 | ~600 | — |
| regras.ativo_banco | Conceitual | Não | ~80 | ~500 | — |
| regras.fases | Procedimental | Não | ~150 | ~700 | — |
| regras.ataque_dano | Conceitual | Não | ~120 | ~700 | — |
| regras.recuo | Conceitual | Não | ~100 | ~500 | — |
| regras.condicoes | Referência | Não | ~150 | ~800 | 5 cards (status) |
| regras.trainer | Referência | Não | ~140 | ~700 | 5 cards (subtipos) |
| regras.evolucao | Conceitual | Não | ~100 | ~600 | 3 cards (linha Charmander) |
| regras.energia | Conceitual | Não | ~100 | ~600 | 3 cards (Básica vs Especial) |
| regras.vencer | Conceitual | Não | ~80 | ~400 | — |
| pesquisar | Procedimental | **Sim (F30.2)** | ~250 | ~500 (enriquecer) | — |
| pesquisar.barra_chips | Procedimental | Não | ~100 | ~400 | — |
| pesquisar.stop_reload | Procedimental | Não | ~80 | ~300 | — |
| pesquisar.lucene | Referência | **Sim (F30.2)** | ~250 | ~600 (enriquecer) | — |
| aba_carta | Procedimental | **Sim (F30.2)** | ~200 | ~400 (enriquecer) | — |
| decks | Conceitual (índice) | Não | ~70 | ~300 | — |
| decks.hub | Procedimental | **Sim (F30.2)** | ~180 | ~500 (enriquecer) | — |
| decks.deckbuilder | Procedimental | **Sim (F30.2)** | ~250 | ~700 (enriquecer) | — |
| decks.regras_construcao | Referência | **Sim (F30.2 — completo, base wiki)** | ~600 | ~700 (refinar linguagem) | 10 cards (já lá) |
| decks.tamanho_alvo | Procedimental | **Sim (F30.2)** | ~150 | ~400 (enriquecer) | — |
| decks.sinergia | Procedimental | **Sim (F30.2)** | ~200 | ~600 (enriquecer) | — |
| decks.importar | Procedimental | **Sim (F30.2)** | ~250 | ~600 (enriquecer) | — |
| decks.exportar | Procedimental | **Sim (F30.2)** | ~200 | ~500 (enriquecer) | — |
| vgc | Conceitual (índice) | **Mantém placeholder** | ~30 | — (F30.4) | — |
| vgc.visao_geral | Conceitual | Mantém placeholder | ~30 | — (F30.4) | — |
| vgc.regras | Referência | Mantém placeholder | ~30 | — (F30.4) | — |
| vgc.equipe | Procedimental | Mantém placeholder | ~30 | — (F30.4) | — |
| vgc.estrategias | Conceitual | Mantém placeholder | ~30 | — (F30.4) | — |
| vgc.recursos_app | Procedimental | Mantém placeholder | ~30 | — (F30.4) | — |
| configuracoes | Referência | **Sim (F30.2)** | ~250 | ~700 (enriquecer) | — |
| atalhos | Referência | Não | ~60 | ~400 | — |
| creditos | Referência | **Sim (F30.2)** | ~150 | ~400 (refinar) | — |
| **glossario** (NOVO 35º) | Referência | NOVO | 0 | ~1500 | — |

## Lacunas que precisam web search

| Tópico | Fonte alvo | URL/query |
| :--- | :--- | :--- |
| Regras Standard rotation atual (2025) | pokemon.com/us | "Pokemon TCG Standard rotation 2025 H I J" |
| ACE SPEC list canônica | bulbapedia | bulbapedia ACE_SPEC |
| Mulligan regra exata | pokemon.com rulebook PDF | "Pokemon TCG mulligan rule" |
| Status conditions detalhes 2024 | bulbapedia | bulbapedia Status_Condition_(TCG) |
| Subtipos Treinador (TPCi 2024) | pokemon.com | "Pokemon TCG Trainer card types" |
| Energia básica vs especial | bulbapedia | bulbapedia Energy_card |
| Evolução (regras + Rare Candy) | bulbapedia | bulbapedia Evolution_(TCG) |

## Plano de execução

1. **Fase B** — Web search dos 7 tópicos (~30min).
2. **Fase C1** — Reescrever 11 nós novos da família regras.* (~2h).
3. **Fase C2** — Enriquecer 12 nós já melhorados em F30.2 (~1h — só refinamento linguístico + tabelas/seções faltantes).
4. **Fase C3** — Criar 35º nó "glossario" com ~30 termos canônicos (~1h).
5. **Fase D** — Script auditar_linguagem_help.py + relatório (~30min).
6. **Fase E** — Adaptar Infantil (mesma estrutura, vocabulário 6+, ~1.5h).
7. Build + test + commit final.
