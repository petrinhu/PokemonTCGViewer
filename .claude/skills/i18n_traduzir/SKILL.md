---
name: i18n_traduzir
description: Orquestra a tradução LLM de todas as strings unfinished nos 6 .ts do projeto (en, ja_JP, de_DE, fr_FR, es_419, es_ES). Dispara 6 agentes Explore/general-purpose paralelos — um por locale — que leem i18n/glossario_oficial.md e geram traduções alinhadas ao TPCi. O orquestrador (este agente principal) revisa as saídas, detecta warnings (terminologia inconsistente, strings vazias, encoding quebrado), aplica via aplicar_traducao.py e adiciona pendências de revisão humana à TODO.md quando relevante. **Acionada automaticamente pelo hook i18n_translate_on_commit.py após cada git commit que deixe unfinished**, ou manualmente via /i18n_traduzir. Cobertura obrigatória: nada de string fica para traduzir depois do sprint.
---

# i18n_traduzir — Orquestrador de tradução LLM paralela

Executa o ciclo completo de tradução do projeto numa única passada,
fechando o "definition of done" do sprint para i18n. Substitui o fluxo
manual de criar JSON por locale + rodar `aplicar_traducao.py`.

## Quando invocar

**Auto (sem o usuário pedir):**
- Quando o hook `i18n_translate_on_commit.py` emite system reminder
  apontando strings unfinished após um `git commit` (cenário canônico).
- Quando você acabou de adicionar `tr()` em código novo e está prestes
  a commitar — antecipa o hook.

**On-demand:**
- Usuário invoca `/i18n_traduzir`.
- Audit/code review encontra unfinished antigo.

## Pré-requisitos

- `i18n/glossario_oficial.md` existe (fonte de verdade TPCi).
- `tools/i18n/aplicar_traducao.py` está executável.
- `cmake --build build_cxx23_strict --target update_translations` roda
  sem erro (lupdate extrai strings). Se falhar, abortar e pedir build.

## Fluxo do orquestrador

### Passo 1 — Inventário
1. Roda `cmake --build build_cxx23_strict --target update_translations`
   para garantir que `lupdate` extraiu strings recém-introduzidas.
2. Para cada locale em `[en, ja_JP, de_DE, fr_FR, es_419, es_ES]`,
   parsea `i18n/ptcgv_<locale>.ts` e coleta entradas
   `<translation type="unfinished">`. Captura também o `<source>` e o
   contexto (`<context><name>...`).
3. Se a interseção de strings unfinished entre os 6 locales for igual
   (caso esperado), basta uma lista única de strings-fonte para os 6.

### Passo 2 — Despacho dos 6 agentes paralelos

Use o tool **Agent** com `subagent_type: "general-purpose"` em **uma
única mensagem com 6 calls** (paralelismo nativo do harness).

Cada agente recebe:

```
TAREFA: traduzir <N> strings de pt-br para <LOCALE> seguindo o glossário
oficial TPCi do projeto PokemonTCGViewer.

GLOSSÁRIO (LEIA INTEGRALMENTE PRIMEIRO):
/home/petrus/IDrive/Documentos/projetos_dev/PokemonTCGViewer/i18n/glossario_oficial.md

REGRAS:
1. Use APENAS terminologia oficial do glossário para termos TCG
   (Pokémon, Trainer, Energy, Item, Supporter, Stadium, Pokémon Tool,
   Ability, Attack, HP/PV/PS/KP, Weakness, Resistance, Bench,
   Active, Prize, Standard/Expanded/Estendido, etc).
2. Mantenha mecânicas (EX, Mega, GX, V, VMAX, VSTAR, ACE SPEC, Tera)
   IDÊNTICAS — nunca traduzir.
3. Preserve placeholders %1, %2, %n EXATAMENTE como aparecem.
4. Preserve trailing whitespace, pontuação e capitalização.
5. Para ja-JP: source-of-truth é pokemon-card.com; nunca usar romaji
   se há equivalente em katakana/kanji oficial.
6. Para es_ES vs es_419: aplique distinções TPCi peninsulares onde
   relevante (Extendido/Expandido, vosotros/ustedes, formal vs
   informal — quando aplicável).

STRINGS A TRADUZIR (cada linha é uma source string, retorne um JSON
{source: tradução} com mesmo número de entradas):

<lista de strings, uma por linha>

OUTPUT: SOMENTE o JSON, sem prosa. Encoding UTF-8.
```

Aguarde os 6 retornos.

### Passo 3 — Revisão do orquestrador

Para cada locale, valide:

1. **JSON válido**: parsea sem erro.
2. **Cobertura**: número de chaves == número de strings pedidas.
3. **Terminologia**: sample 20% das strings traduzidas; se contiver
   termo TCG que diverge do glossário, marque warning.
4. **Placeholders intactos**: `%1`, `%2`, `%n` aparecem nas mesmas
   posições.
5. **Encoding**: bytes válidos UTF-8; nada de mojibake (`�`, `ã€`).
6. **Strings vazias**: nenhuma tradução pode ser string vazia.

Casos com warning vão para `TODO.md` como pendência **Alta** descritiva
(ID `PEND-i18n-revisao-<locale>-<hash-da-string>`):

```
| PEND-i18n-revisao | I18N | Revisão humana de tradução `<locale>`:
string `"<source[:60]>"` traduzida como `"<traducao>"` levantou warning
`<motivo>`. Conferir contra glossário oficial e ajustar manualmente em
`i18n/traducoes_<locale>.json` + `aplicar_traducao.py <locale>`. | Alta | — | Baixa | ⏳ Pendente | — |
```

### Passo 4 — Aplicação

Para cada locale:
1. Lê `i18n/traducoes_<locale>.json` existente.
2. Faz `update()` com as traduções novas (idempotente; pre-existentes
   ficam intactas).
3. Escreve o JSON com `indent=4, ensure_ascii=False`.
4. Roda `python3 tools/i18n/aplicar_traducao.py <locale>` e captura
   o output (deve mostrar "0 pendentes").

### Passo 5 — Build + commit

1. Roda `cmake --build build_cxx23_strict -j` (re-executa lrelease,
   gera `.qm` atualizados).
2. Roda `ctest --test-dir build_cxx23_strict -R smoke --output-on-failure`
   para garantir que `test_smoke_layout_alemao` continua verde.
3. Faz `git add i18n/ TODO.md` e commita com mensagem:
   ```
   feat(i18n): traduções LLM nos 6 locales (orquestrador i18n_traduzir)

   <N> strings × 6 locales = <N×6> traduções. Glossário oficial TPCi
   consultado. <X> warnings registrados na TODO.md como PEND-i18n-revisao
   para revisão humana. Badge γ permanece (extra-human-reviewed=false).
   ```

## Mensagem de status no fim

Sempre termine reportando:
- Total de strings traduzidas
- Locales fechados
- Warnings/pendências geradas
- Próximo passo (push, ou continuar trabalho)

## Falhas e fallbacks

- **Agente falha** (timeout, rate limit): re-tenta 1x com prompt menor
  (lote de strings dividido em metades). Se ainda falhar, marca o
  locale como pendência alta na TODO e segue.
- **JSON inválido retornado**: tenta parse leniente; se não recuperar,
  marca pendência alta para o locale.
- **lupdate falha**: pede para o usuário rodar build manualmente
  e abortar.
- **aplicar_traducao.py falha**: log do output e pendência alta.

Nunca silencie erro — registre como PEND-i18n-revisao com prioridade
Alta para que o usuário decida.
