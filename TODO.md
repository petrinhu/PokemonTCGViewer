> **ESTRUTURA CANÔNICA DO ARQUIVO — NÃO QUEBRAR A TABELA:** (1) **Comentários e instruções** (só no cabeçalho, acima da tabela) · (2) **TABELA UNIFICADA** (exatamente uma tabela markdown de trabalho: `| ID | Onda | … | Status |`) · **EOF** imediatamente após a última linha da tabela. **Proibido:** segunda tabela; linha em branco **dentro** da tabela (o Markdown parte o arquivo em várias tabelas); qualquer seção de checklist/INBOX/WSJF **depois** da tabela (isso vai no cabeçalho).

# TODO — PokemonTCGViewer

Arquivo canônico de pendências, auditoria técnica e conformidade com o contrato. Ordenado por **ordem de execução** (de cima para baixo); a coluna **Onda** marca passos de igual valor paralelizáveis.

## Legenda

- **Onda**: `W1`…`W9` (leva de execução; itens da mesma onda não dependem entre si e podem rodar em paralelo) · `—` para itens concluídos ou fora do fluxo.
- **Grupo**: `FUNC` (funcionalidade) · `TESTE` · `AUDIT` (auditoria técnica) · `CONTRATO` (conformidade mandatória) · `BUG` (achado concreto de auditoria) · `I18N` · `LEGAL` (licença/compliance) · `DOC`.
- **Prioridade**: `Crítica` · `Alta` · `Média` · `Baixa`.
- **Pré-requisito**: `—` (nenhum) ou ID(s) que precisam estar concluídos antes.
- **Dificuldade**: `Alta` · `Média` · `Baixa` (usada como Job Size no WSJF).
- **Status**: ✅ Concluído · 🔄 Em andamento · 🟡 Parcial · ⏳ Pendente · 💡 Decisão tomada · 🎨 Pendente design/decisão · 🔍 Pendente verificação.
- **Estado Auditado**: `—` (não auditado) · `✓` (auditado e aprovado) · `⚠` (auditado com ressalvas).

> **Última auditoria executada: 2026-06-05** — dossiê completo em `docs/auditoria/` (7 capítulos: arquitetura, segurança, código C++, testes, acessibilidade, i18n, licenças). Auditoria anterior: 2026-04-24 (`reports/auditoria_final.md`, score 61/100). Achados novos entram no plano ativo com prefixo `AUD-*`.

> **Nota de fidelidade**: descrições completas das funcionalidades concluídas vivem em `CHANGELOG.md` e `docs/superpowers/specs/` (regra docs-hub — não duplicar). As ressalvas `⚠` das funcionalidades F1–F24 referenciavam N1–N15/C1–C8/H1, **todos confirmados corrigidos** na auditoria 2026-06-05; `⚠` mantido apenas onde há achado novo (F31.x.1, F34.2, F39, F42).

## Scoring WSJF (justificativa da ordem)

`CoD = Valor + Criticidade + Redução de Risco` · `WSJF = CoD / Job Size` (escalas 1–20). Rank = WSJF decrescente. Itens cosméticos batelados (AUD-LIMP) e features de produto de baixo valor relativo omitidos da tabela detalhada (anti-OE, porte solo).

- **#1 · AUD-COD-1 (3 UAF)** (onda W1) · Valor 14 · Criticidade 20 · Red. Risco 20 · **CoD 54** ÷ Job Size 3 = **WSJF 18.0**
- **#2 · AUD-I18N-5 (de_DE)** (onda W1) · Valor 8 · Criticidade 9 · Red. Risco 6 · **CoD 23** ÷ Job Size 2 = **WSJF 11.5**
- **#3 · AUD-A11Y-2 (foco)** (onda W2) · Valor 14 · Criticidade 16 · Red. Risco 14 · **CoD 44** ÷ Job Size 4 = **WSJF 11.0**
- **#4 · AUD-SEC-4 (SSRF/chave)** (onda W1) · Valor 12 · Criticidade 15 · Red. Risco 16 · **CoD 43** ÷ Job Size 4 = **WSJF 10.8**
- **#5 · AUD-COD-7 (Lucene)** (onda W1) · Valor 13 · Criticidade 11 · Red. Risco 10 · **CoD 34** ÷ Job Size 4 = **WSJF 8.5**
- **#6 · AUD-I18N-1 (12 tr)** (onda W4) · Valor 14 · Criticidade 14 · Red. Risco 12 · **CoD 40** ÷ Job Size 5 = **WSJF 8.0**
- **#7 · AUD-A11Y-1 (teclado)** (onda W2) · Valor 15 · Criticidade 16 · Red. Risco 14 · **CoD 45** ÷ Job Size 8 = **WSJF 5.6**
- **#8 · AUD-QA-5 (test F42)** (onda W3) · Valor 11 · Criticidade 9 · Red. Risco 16 · **CoD 36** ÷ Job Size 5 = **WSJF 7.2**
- **#9 · AUD-A11Y-3 (contraste claro)** (onda W2) · Valor 15 · Criticidade 14 · Red. Risco 12 · **CoD 41** ÷ Job Size 8 = **WSJF 5.1**
- **#10 · AUD-QA-2 (test infra)** (onda W3) · Valor 12 · Criticidade 10 · Red. Risco 17 · **CoD 39** ÷ Job Size 8 = **WSJF 4.9**
- **#11 · AUD-I18N-7 + CI** (onda W4) · Valor 11 · Criticidade 9 · Red. Risco 12 · **CoD 32** ÷ Job Size 5 = **WSJF 6.4**
- **#12 · AUD-SEC-1 (cripto)** (onda W3) · Valor 11 · Criticidade 12 · Red. Risco 14 · **CoD 37** ÷ Job Size 10 = **WSJF 3.7**
- **#13 · AUD-ARQ-1 (god module)** (onda W5) · Valor 9 · Criticidade 6 · Red. Risco 11 · **CoD 26** ÷ Job Size 10 = **WSJF 2.6**
- **#14 · F31.x.2 (Help nativo)** (onda W4) · Valor 13 · Criticidade 8 · Red. Risco 6 · **CoD 27** ÷ Job Size 16 = **WSJF 1.7**
- **#15 · AUD-LEGAL-1 (licença)** (onda W7) · Valor 18 · Criticidade 18 · Red. Risco 20 · **CoD 56** ÷ Job Size 4 = **WSJF 14.0**¹
- **#16 · AUD-LEGAL-2/3 (IP)** (onda W7) · Valor 17 · Criticidade 17 · Red. Risco 18 · **CoD 52** ÷ Job Size 8 = **WSJF 6.5**¹
- **#17 · F40 / F36 / F41 (produto)** (onda W6) · Valor 12 · Criticidade 6 · Red. Risco 4 · **CoD 22** ÷ Job Size 9 = **WSJF 2.4**
- **#18 · F33 (release)** (onda W8) · Valor 20 · Criticidade 12 · Red. Risco 8 · **CoD 40** ÷ Job Size 18 = **WSJF 2.2**

¹ **AUD-LEGAL-1/2/3 têm WSJF altíssimo** (bloqueiam release e são one-way-door irreversível após publicação) mas são **decisões do líder**, não execução de engenharia — por isso ficam em W7 (gate de pré-release) e não em W1. Recomenda-se **decidi-las cedo** via AskUserQuestion mesmo que a implementação fique para W7/W8, pois condicionam todo o trabalho de empacotamento.

**Leitura da ordem**: W1 sobe ao topo porque junta crash real (UAF, máxima redução de risco) + correções triviais de alto valor. Acessibilidade (W2) vem antes de segurança-cripto (W3) por ser bloqueador legal (LBI) de menor esforço. i18n (W4) fecha o F31 (desbloqueia F33). Débito de código (W5) e produto (W6) precedem o gate legal (W7) e o empacotamento (W8). Wiki/docs iniciante (W9) é item fixo de fim-de-tabela.

## Nota sobre o histórico concluído (auditado)

Funcionalidades e verificações já entregues. Descrições completas em `CHANGELOG.md` e `docs/superpowers/specs/`.

> **Fusão de tabelas (2026-08-20):** `## Plano ativo — ordenado por onda` (55 itens) e `## Histórico concluído (auditado)` (66 itens) viraram UMA tabela só, na ordem original: plano ativo primeiro, histórico depois. Zero ID em comum entre as duas. A tabela de scoring WSJF (sem coluna Status) virou os bullets acima. O que separa ativo de histórico agora é a coluna Status de cada linha.

> **Conversão de Status (2026-08-20):** 11 linhas traziam `✅ Concluído (W4, 2026-06-05)`, fora do vocabulário fechado. A célula de Status passou a `✅ Concluído` e o carimbo `(entregue na onda W4, 2026-06-05)` foi para o fim da Descrição Técnica; nenhuma informação perdida.

## TABELA UNIFICADA

| ID | Onda | Grupo | Descrição Técnica | Prioridade | Pré-requisito | Dificuldade | Status | Estado Auditado |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| AUD-COD-1 | W1 | BUG | **3 use-after-free — CONCLUÍDO + VERIFICADO 2026-06-05**: `QPointer<Widget> self` + guarda `if(!self)return` em `AbaCarta`, `StripCartasDeck`, `PainelBuscaCartas`; `loadFromData` checado no strip. Consolida AUD-COD-2/3/5. **Verificado sob ASan** (T4): `test_uaf_callbacks` reproduz destruição-com-callback-em-vôo e passa limpo; suíte 31/31 sob ASan sem erro de sanitizer. | Crítica | — | Baixa | ✅ Concluído | ✓ |
| AUD-SEC-4 | W1 | BUG | **Fix aplicado 2026-06-05**: helper `redirectPermitido` no `ClienteHttp` — segue 3xx só para allowlist (`pokemontcg.io`/`limitlesstcg.com` + subdomínios), recusa downgrade `https→http`, aborta o resto (SSRF / vazamento de `X-Access-Key`). Build+suíte verdes. **Teste dedicado de redirect (mock 3xx) recomendado.** | Alta | — | Baixa | 🔍 Pendente verificação | — |
| AUD-COD-7 | W1 | BUG | **Concluído 2026-06-05**: `escaparLucene` (escapa metacaracteres Lucene) aplicado em `parteNome` antes de injetar curingas — fecha query malformada/injeção (Ho-Oh, Type: Null, termo com `:`/`-`/`(`). +2 testes verdes (`nomeComHifen`, `nomeComDoisPontos`). Cobre AUD-SEC-5 no lucene_builder (scrydex/busca simples ainda aberto). | Alta | — | Baixa | ✅ Concluído | ✓ |
| AUD-I18N-5 | W1 | I18N | **Concluído 2026-06-05**: `MATCHT/MATCHEN` → `ENTSPRICHT/ENTSPRECHEN` no de_DE, com concordância dativa (`IRGENDEINEM`/`ALLEN`). Corrigido em `traducoes_de_DE.json` + `ptcgv_de_DE.ts`; `.qm` regenerado (393 finished). **Encerra** PEND-i18n-revisao (de_DE). | Alta | — | Baixa | ✅ Concluído | ✓ |
| AUD-A11Y-1 | W2 | BUG | **Fix 2026-06-05**: `LabelCartaClicavel` ganhou `setFocusPolicy(StrongFocus)` + `keyPressEvent` (Enter/Espaço → clique) + foco visível. Alcançável/acionável por teclado. WCAG 2.1.1. Falta validação manual Orca. | Crítica | — | Média | 🔍 Pendente verificação | — |
| AUD-A11Y-2 | W2 | BUG | **Fix 2026-06-05**: `FocusHalo` Claro escurecido p/ AA (#1D8EC9, 3.19:1) + bloco `:focus` (2px) no QSS para botões/chips/radios/checkboxes/abas (padding compensado). Falta validação manual Orca. | Crítica | — | Baixa | 🔍 Pendente verificação | — |
| AUD-A11Y-3 | W2 | BUG | **Concluído 2026-06-05** (art-director + verificação): paleta Breeze **Claro** reescalada p/ WCAG AA (isohue/anisoluminância) + 3 tokens "de texto" (`acentoTexto`/`negativoTexto`/`avisoTexto`) separados dos de preenchimento. Textos inline migrados. 15 pares recalculados ≥AA. **Identidade Breeze preservada; aguarda OK visual do líder.** | Crítica | — | Média | 🔍 Pendente verificação | — |
| AUD-A11Y-4 | W2 | BUG | **Concluído 2026-06-05**: paleta **Escuro** ajustada p/ AA (SubTexto #9AA7A8, Positivo #2ECC71, Negativo #EE817E, Borda #7C8186); Acento/Aviso já passavam. Verificado. | Alta | AUD-A11Y-3 | Baixa | ✅ Concluído | ✓ |
| AUD-A11Y-NOMES | W2 | CONTRATO | **Fix 2026-06-05**: `setAccessibleName` por carta nos checkboxes F38 (A11Y-5) · tooltip+nome nos chips F34.2 subtipo/letra (A11Y-6) · `setAccessibleName` nos campos de busca splash/deck (A11Y-9) · chips com `minimumSize` 36×28/40×32 (A11Y-8) · tab order = ordem de criação lógica (Qt pula desabilitados), `setTabOrder` explícito dispensado (A11Y-10). Falta validação Orca. | Alta | — | Média | 🔍 Pendente verificação | — |
| AUD-SEC-1 | W3 | CONTRATO | **Concluído 2026-06-05** (decisão do líder: cripto local endurecida): `GerenciadorChaves` migrado p/ **AES-256-GCM** (AEAD) + **PBKDF2-HMAC-SHA256 600k** + **salt aleatório por instalação** (`kdf_meta`). Consolida AUD-SEC-1/2/3. `test_gerenciador_chaves` (round-trip, adulteração detectada, sem vazamento de plaintext, remoção) verde. Dados CBC antigos falham → re-entrada da chave (1×). | Alta | — | Média | ✅ Concluído | ✓ |
| AUD-SEC-7 | W3 | BUG | **Concluído 2026-06-05**: paste limitado a 64 KB no `AbaDecks::importarTexto`; `quantidade` com `qBound(1,…,60)` nos parsers PTCGL (`serializador_ptcgl`) e Limitless (`parsear_decklist_limitless`). | Média | — | Baixa | ✅ Concluído | ✓ |
| AUD-QA-2 | W3 | TESTE | **Concluído 2026-06-05**: testes retroativos de infra — `gerenciador_chaves`, parser de decklist Limitless, `scrydex` (+4 robustez) e **`resultados_limitless`** (`parsearResultado` exposto estático + `test_repositorio_resultados_limitless`). Eleva A6 (0%/7%/31% → cobertos). A orquestração assíncrona (dispatcher `filtrarResultadosPorCarta`) segue sem teste — só o parse foi exposto. | Alta | — | Média | ✅ Concluído | ✓ |
| AUD-QA-5 | W3 | TESTE | **Parcial 2026-06-05**: atalhos **globais** do F42 (Ctrl+W, Ctrl+Shift+A/T/L) testados em `test_janela_principal`. **Faltam** os contextuais (AbaDecks Ctrl+N, AbaDeckbuilder Ctrl+Del, AbaPesquisa Esc/F5/Ctrl+Shift+F, diálogos) — exigem dirigir cada widget. | Alta | — | Baixa | 🟡 Parcial | — |
| AUD-QA-6 | W3 | TESTE | **Concluído 2026-06-05** (smoke): `test_janela_principal` constrói a `JanelaPrincipal` com DB isolado (`setTestModeEnabled`), valida QMenuBar + QStatusBar (fatias) + QStackedWidget central do F39. Regressão F25.0.2 (deck duplicado) não coberta (path privado de abertura de deck). | Alta | — | Média | 🟡 Parcial | — |
| T4 | W3 | TESTE | **Concluído 2026-06-05**: opção `-DSANITIZE=ON` no CMake (ASan+UBSan); build `build_asan/` + suíte 31/31 sob ASan/UBSan **sem nenhum erro de sanitizer**. Inclui `test_uaf_callbacks` (regressão dos 3 UAF). | Alta | — | Média | ✅ Concluído | ✓ |
| AUD-SEC-6 | W3 | TESTE | **Concluído 2026-06-05**: `gitleaks` consertado (`/usr/local/bin/gitleaks` quebrado → `.broken.bak`; resolve real 8.30.0); `osv-scanner` 2.3.8 instalado (`~/go/bin`, gate T12); `grype` 0.112.0 presente (cobre T5/deps). Obs: projeto C++/CMake sem manifest p/ osv-scan — fica como gate CI. | Média | — | Baixa | ✅ Concluído | ✓ |
| AUD-I18N-1 | W4 | I18N | Envolver os **12 QMessageBox PT-BR hardcoded** em `tr()` (`aba_carta.cpp:175,183,192`; `dialogo_escolher_deck.cpp:116`; `aba_decks.cpp:175,194,242,267`; `aba_deckbuilder.cpp:180,196`) + `lupdate` + traduzir nos 6 locales (hoje intraduzíveis). Consolida AUD-I18N-1/2. Viola `feedback_i18n_enforce`. (entregue na onda W4, 2026-06-05) | Crítica | — | Baixa | ✅ Concluído | ✓ |
| AUD-I18N-7 | W4 | I18N | Reinjetar metadados do badge γ (`extra-translation-source`/`extra-human-reviewed`) nos 6 `.ts` (exigência do F31; hoje ausentes → badge nunca aparece). (entregue na onda W4, 2026-06-05) | Alta | — | Baixa | ✅ Concluído | ✓ |
| AUD-I18N-CI | W4 | I18N | Corrigir o gate de cobertura do F31 para medir **divergência-da-source** (não ausência de `unfinished`) — hoje dá falso-verde com 95% de fallback EN. (entregue na onda W4, 2026-06-05) | Alta | — | Baixa | ✅ Concluído | ✓ |
| F31.3.2 | W4 | FUNC | Tradução nativa do Help **ja_JP** (63/66 strings = fallback EN). = AUD-I18N-3. (entregue na onda W4, 2026-06-05) | Média | F31.3.1 | Alta | ✅ Concluído | ✓ |
| F31.4.2 | W4 | FUNC | Tradução nativa do Help **de_DE** + re-rodar `test_smoke_layout_alemao`. (entregue na onda W4, 2026-06-05) | Média | F31.4.1 | Alta | ✅ Concluído | ✓ |
| F31.5.2 | W4 | FUNC | Tradução nativa do Help **fr_FR**. (entregue na onda W4, 2026-06-05) | Média | F31.5.1 | Alta | ✅ Concluído | ✓ |
| F31.6.2 | W4 | FUNC | Tradução nativa do Help **es_419**. (entregue na onda W4, 2026-06-05) | Média | F31.6.1 | Alta | ✅ Concluído | ✓ |
| F31.7.2 | W4 | FUNC | Tradução nativa do Help **es_ES**. (entregue na onda W4, 2026-06-05) | Média | F31.7.1 | Alta | ✅ Concluído | ✓ |
| AUD-I18N-6 | W4 | I18N | Revisão linha-a-linha do espanhol (~42 strings; divergências es_419 vs es_ES do glossário TPCi). (entregue na onda W4, 2026-06-05) | Média | F31.6.2, F31.7.2 | Média | ✅ Concluído | ✓ |
| PEND-i18n-F38 | W4 | I18N | Revisar tradução do diálogo de confirmação F38 nos 6 locales (ja_JP contra pokemon-card.com; gênero fr/es). (entregue na onda W4, 2026-06-05) | Média | — | Baixa | ✅ Concluído | ✓ |
| F31 | W4 | FUNC | Fechar o **master i18n** (UI completa; pendia só o Help). (entregue na onda W4, 2026-06-05) | Média | F31.3.2, F31.4.2, F31.5.2, F31.6.2, F31.7.2 | Média | ✅ Concluído | ✓ |
| AUD-ARQ-1 | W5 | CONTRATO | Decompor `janela_principal.cpp` (**1158L**, regressão A9/C3): extrair `DialogoSobre` (~160L) + `ConstrutorMenuPrincipal` (~233L); nenhuma função >40L. | Média | — | Média | ⏳ Pendente | — |
| AUD-ARQ-2 | W5 | CONTRATO | Renomear constantes `kCamelCase`→ALL_CAPS (`kOrdem`/`kSemFiltro`/`kVazio` em `exportador_pdf_decklist.cpp:57`, `regulamentos.cpp:6,16`) + regra de lint anti-`k[A-Z]`. | Baixa | — | Baixa | ⏳ Pendente | — |
| AUD-COD-6 | W5 | BUG | Blindar `fade_widget`/`HoverAnimator` contra duplo `setGraphicsEffect` no mesmo widget (UAF latente — hoje alvos disjuntos não disparam). | Média | — | Baixa | ⏳ Pendente | — |
| AUD-LIMP | W5 | AUDIT | **Limpeza cosmética consolidada**: dead code F39 em `janela_principal.h` (ARQ-3) · remover `Qt6::Gui` de `infraestrutura/CMakeLists` (ARQ-4) · hex `#C0992A`→`tema::vstar()` (ARQ-5) · magic numbers de layout (ARQ-6) · `MAX_COPIAS_POR_NOME` const (COD-8) · cachear template QSS (COD-9) · coalescer overlays de tema (COD-10) · remover repos mortos `tcgdex`/`composto` (QA-7) · `tr("Pokémon")` (I18N-8) · instalar `gcovr` (QA-8) · `-D_FORTIFY_SOURCE=2` no Release (QA-9). | Baixa | — | Baixa | ⏳ Pendente | — |
| F40 | W6 | FUNC | Refactor do `DialogoConfiguracoes` (sidebar + busca + live preview + rodapé padronizado). **Inclui** toggle "Reduzir animações" (AUD-A11Y-7) + página "Privacidade" (AUD-LEGAL-11). | Média | — | Média | ⏳ Pendente | — |
| F36 | W6 | FUNC | Lista de decks com thumbnails (grade visual, toggle Lista/Grade). | Média | F25 | Média | ⏳ Pendente | — |
| F41 | W6 | FUNC | Humanização de textos da UI (frase a frase, 3 sugestões + opção aberta). | Baixa | F31 | Média | ⏳ Pendente | — |
| F34.3 | W6 | FUNC | Filtros adicionais na busca avançada (recuo, dano, ano, ilustrador). | Baixa | F34.2 | Média | ⏳ Pendente | — |
| F31.2 | W6 | FUNC | Engine de mapeamento Pokémon ja↔en↔pt-br (banco próprio Dex→nomes). | Baixa | F31 | Alta | ⏳ Pendente | — |
| F30.4 | W6 | FUNC | Popular conteúdo wiki dos 5 nós VGC do Help. | Média | F30.3, F35 fase 2 | Média | ⏳ Pendente | — |
| F30.5 | W6 | FUNC | Tradução LLM do conteúdo VGC nos 6 locales. | Baixa | F30.4, F31 | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-1 | — | LEGAL | **RESOLVIDO (AGPL-3.0)**: licença trocada para **GNU Affero General Public License v3.0** (software livre / copyleft forte, OSI-approved). Permite redistribuição **inclusive comercial** com código-fonte aberto sob mesma licença + cláusula de rede §13. **Desbloqueia F33** e facilita Flathub (FOSS). Compatível com Qt LGPL-3.0. Atualizado em LICENSE, README, diálogo Sobre e Help (6 locales). Substitui a decisão anterior (PolyForm). | Crítica | — | Baixa | ✅ Concluído | ✓ |
| AUD-LEGAL-2 | — | LEGAL | Arte de carta Pokémon embarcada (`charizard_*.png`, `pikachu_splash.png`, IP TPCi). **Decisão do líder 2026-06-05: risco consciente (fan-made)** — manter, apoiado no disclaimer "não oficial/não afiliado" (Sobre + Créditos) e no caráter estritamente não-comercial. Não bloqueia mais F33. | Crítica | — | Média | 💡 Decisão tomada | — |
| AUD-LEGAL-3 | — | LEGAL | Símbolos de tipo/energia (`resources/images/{Fire…Colorless}.png`, IP TPCi) embarcados. **Decisão do líder 2026-06-05: risco consciente (fan-made)**. (README não cita `.webp` — a inexatidão está só no histórico F16, sem ação.) | Baixa | — | Baixa | 💡 Decisão tomada | — |
| AUD-LEGAL-5 | W7 | LEGAL | Criar `NOTICE` + `THIRD_PARTY.md` + `LICENSES/openssl-Apache-2.0.txt` + `LICENSES/qt-LGPL-3.0.txt` (atribuição OpenSSL/Qt/SQLite). | Alta | — | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-7 | W7 | LEGAL | Ler/arquivar ToS atuais do pokemontcg.io/Scrydex; aplicar atribuição se exigida; confirmar permissão de cache local. | Alta | — | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-8 | W7 | LEGAL | Verificar ToS do Limitless; documentar scraping responsável (rate-limit, User-Agent identificável, robots.txt). | Média | — | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-10 | — | LEGAL | **Concluído (AGPL-3.0)**: nó Créditos do Help reescrito para AGPL-3.0 (uso livre inclusive comercial, copyleft, §13 rede) nos modos infantil+adulto + retraduzido nos 6 locales. Diálogo Sobre idem. | Média | AUD-LEGAL-1 | Baixa | ✅ Concluído | ✓ |
| T3 | W7 | TESTE | Fuzzing de inputs de busca (instalar afl++/libFuzzer). | Média | AUD-QA-2 | Alta | ⏳ Pendente | — |
| T6 | W7 | TESTE | Teste de API (instalar `hurl` ou `curl`+asserts). | Média | — | Média | ⏳ Pendente | — |
| T9 | W7 | TESTE | Superfície de rede (`nmap`+`strace` no app em execução). | Baixa | — | Baixa | ⏳ Pendente | — |
| T11 | W7 | TESTE | Mock de rede com payloads malformados (regressão de parsing). | Média | T3 | Alta | ⏳ Pendente | — |
| AUD-LEGAL-4 | W8 | LEGAL | Windows: **linkagem dinâmica** (windeployqt) em vez de static Qt LGPL, ou publicar object files + relink. Atualizar `project_f33_3_windows_release`. | Crítica | AUD-LEGAL-1 | Média | ⏳ Pendente | — |
| AUD-LEGAL-6 | W8 | LEGAL | Conformidade Qt LGPL na distribuição (Qt separável + aviso + direito de relink). | Alta | AUD-LEGAL-1 | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-9 | W8 | LEGAL | Flathub: app-id neutro, disclaimer "community package, not officially supported", screenshots sem arte oficial. | Média | AUD-LEGAL-1 | Baixa | ⏳ Pendente | — |
| AUD-LEGAL-12 | W8 | LEGAL | MetaInfo AppStream válido (license SPDX, summary EN, screenshots limpos). | Baixa | AUD-LEGAL-1 | Baixa | ⏳ Pendente | — |
| F33 | W8 | FUNC | **Release multi-plataforma** (F33.1 CI · F33.2 Flatpak · F33.3 Windows · F33.4 .deb · F33.5 .rpm · F33.6 AUR). Tag `v1.0.0` ao iniciar. Bloqueadores legais 1/2/3 resolvidos; resta AUD-LEGAL-4 (linkagem Qt). | Alta | F31, F36, F40, F41, T3, T6, T9, T11, AUD-LEGAL-4 | Alta | ⏳ Pendente | — |
| DOC-WIKI | W9 | DOC | Wiki do repo (Codeberg/Forgejo wiki-native) + documentação `.md` extensa em registro **didático para iniciante em computação** (deriva de `docs/`, linka sem duplicar). Execução via `technical-writer`/`ux-writer`. | Baixa | F33 | Média | ⏳ Pendente | — |
| F1 | — | FUNC | Arquitetura em 4 camadas com dependências dirigidas | Crítica | — | Alta | ✅ Concluído | ✓ |
| F2 | — | FUNC | Integração com API de cartas (atual: pokemontcg.io/Scrydex) | Crítica | F1 | Alta | ✅ Concluído | ✓ |
| F3 | — | FUNC | Integração com Limitless TCG (endpoints públicos) | Alta | F1 | Média | ✅ Concluído | ✓ |
| F4 | — | FUNC | Cache local SQLite com TTL e limpeza | Alta | F1 | Média | ✅ Concluído | ✓ |
| F5 | — | FUNC | Criptografia AES-256 para chaves de API (ver AUD-SEC-1: migrar p/ AEAD) | Alta | F1 | Alta | ✅ Concluído | ⚠ |
| F6 | — | FUNC | UI dark com sistema de navegação | Alta | F1 | Média | ✅ Concluído | ✓ |
| F7 | — | FUNC | Pilha de rede: URL, SSL, parsing, timeout/abort | Crítica | F2 | Alta | ✅ Concluído | ✓ |
| F7.1 | — | FUNC | Loading spinner com porcentagem real | Alta | F7 | Média | ✅ Concluído | ✓ |
| F7.2 | — | FUNC | Avisos visuais de erro/sucesso (toast/status bar) | Alta | F7 | Baixa | ✅ Concluído | ✓ |
| F8 | — | FUNC | `AbaCarta` exibe dados completos da carta | Crítica | F2 | Alta | ✅ Concluído | ⚠ |
| F9 | — | FUNC | Número `NUMERO/TOTAL` no título da aba | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F10 | — | FUNC | Fallback de imagem webp→jpg→png com `QPointer` | Alta | F8 | Média | ✅ Concluído | ✓ |
| F11 | — | FUNC | Logs em pontos críticos (rede, parsing, cache) | Alta | F1 | Baixa | ✅ Concluído | ✓ |
| F12 | — | FUNC | Status bar sempre visível na `AbaCarta` | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F13 | — | FUNC | Tela de Pokémon: habilidades, VSTAR Power, GX Attack | Alta | F8 | Alta | ✅ Concluído | ✓ |
| F14 | — | FUNC | Filtros funcionais na pesquisa | Alta | F6 | Média | ✅ Concluído | ✓ |
| F15 | — | FUNC | Tema Breeze Light/Dark centralizado | Alta | F6 | Alta | ✅ Concluído | ✓ |
| F15.1 | — | FUNC | Botão Light/Dark/Auto | Alta | F15 | Média | ✅ Concluído | ✓ |
| F15.2 | — | FUNC | QSS consistente em todos os widgets | Alta | F15 | Alta | ✅ Concluído | ✓ |
| F16 | — | FUNC | Ícones de tipo inline (ver AUD-LEGAL-3: IP) | Alta | F13 | Média | ✅ Concluído | ⚠ |
| F17 | — | FUNC | Ícones de alternância de tema 36×36 | Alta | F15.1 | Baixa | ✅ Concluído | ✓ |
| F18 | — | FUNC | Filtros reaplicados ao grid | Alta | F14 | Média | ✅ Concluído | ✓ |
| F19 | — | FUNC | Remoção de fontes TCGdex/API v1 | Alta | F2 | Baixa | ✅ Concluído | ✓ |
| F20 | — | FUNC | Render de ícone de tipo em `QLabel` | Alta | F16 | Média | ✅ Concluído | ✓ |
| F21 | — | FUNC | Botão de reload na barra de pesquisa | Média | F14 | Baixa | ✅ Concluído | ✓ |
| F22 | — | FUNC | Filtros como chips toggleáveis | Alta | F14 | Média | ✅ Concluído | ✓ |
| F23 | — | FUNC | Splash com zoom na carta | Alta | F13 | Média | ✅ Concluído | ✓ |
| F24 | — | FUNC | Exibir dano de cada golpe | Alta | F13 | Média | ✅ Concluído | ✓ |
| F28 | — | FUNC | Exibir resistências na ficha | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F29 | — | FUNC | Botão Stop na pesquisa (`QNetworkReply::abort()`) | Alta | F14 | Média | ✅ Concluído | ✓ |
| F25 | — | FUNC | Deckbuilder: criar/editar/salvar/validar/exportar | Alta | F6, F8 | Alta | ✅ Concluído | ✓ |
| F25.0.1–0.9 | — | FUNC | Hub de decks, bugfixes, tamanho-alvo, prefetch (9 subitens) | Média | F25 | Média | ✅ Concluído | ✓ |
| F25.1 | — | FUNC | Sinergia — motor de sugestões por torneios | Média | F25, F27 | Alta | ✅ Concluído | ✓ |
| F25.2 | — | FUNC | Importar deck do Limitless por URL/ID | Média | F25, F27 | Média | ✅ Concluído | ✓ |
| F25.3 | — | FUNC | Regra ACE SPEC (1 por deck) | Alta | F25 | Baixa | ✅ Concluído | ✓ |
| F26 | — | FUNC | Decklist em PDF (QPrintPreviewDialog) | Alta | F25 | Média | ✅ Concluído | ✓ |
| F27 | — | FUNC | Scraping de torneios no Limitless sem API | Alta | F3 | Média | ✅ Concluído | ✓ |
| F30 / F30.0 / F30.1 | — | FUNC | Help interativo (Infantil/Adulto, ~34 nós) | Média | — | Média | ✅ Concluído | ✓ |
| F30.2 | — | FUNC | Correções de conteúdo do Help pré-tradução | Alta | F30, F30.1 | Média | ✅ Concluído | ✓ |
| F30.3 | — | FUNC | Refactor wiki-grade do Help (ISO 26514 + glossário) | Alta | F30, F30.2 | Alta | ✅ Concluído | ✓ |
| F31.3.1 | — | FUNC | Tradução nativa da **UI** ja_JP (badge γ pendente: AUD-I18N-7) | Baixa | F31 | Média | ✅ Concluído | ⚠ |
| F31.4.1 | — | FUNC | Tradução nativa da UI de_DE | Baixa | F31 | Média | ✅ Concluído | ⚠ |
| F31.5.1 | — | FUNC | Tradução nativa da UI fr_FR | Baixa | F31 | Média | ✅ Concluído | ⚠ |
| F31.6.1 | — | FUNC | Tradução nativa da UI es_419 | Baixa | F31 | Média | ✅ Concluído | ⚠ |
| F31.7.1 | — | FUNC | Tradução nativa da UI es_ES | Baixa | F31 | Média | ✅ Concluído | ⚠ |
| F32 | — | FUNC | Tema Breeze embutido (ver AUD-A11Y-3/4: contraste) | Média | — | Média | ✅ Concluído | ⚠ |
| F32.1 | — | FUNC | Animações via `QPropertyAnimation` (ver AUD-COD-6, A11Y-7) | Baixa | F32 | Média | ✅ Concluído | ⚠ |
| F34 / F34.1 | — | FUNC | Busca em 2 modos (simples + filtros pós) | Alta | F14, F37 | Média | ✅ Concluído | ✓ |
| F34.2 | — | FUNC | Busca avançada (`DialogoBuscaAvancada`) — ver AUD-A11Y-6, COD-7 | Alta | F34, F37 | Alta | ✅ Concluído | ⚠ |
| F35 | — | FUNC | Placeholders de UI para VGC (modo paralelo) | Média | — | Baixa | ✅ Concluído | ✓ |
| F37 | — | FUNC | Configuração de rotação Standard | Alta | — | Baixa | ✅ Concluído | ✓ |
| F38 | — | FUNC | Deletar cartas selecionadas no Deckbuilder (ver AUD-A11Y-5) | Alta | F25 | Baixa | ✅ Concluído | ⚠ |
| F39 | — | FUNC | Reestruturação UI clássica (MenuBar/StatusBar/QStackedWidget) — **sem teste** (AUD-QA-6) + dead code (AUD-ARQ-3) | Alta | F35 | Alta | ✅ Concluído | ⚠ |
| F42 | — | FUNC | Atalhos de teclado abrangentes — **sem teste** (AUD-QA-5) | Média | — | Média | ✅ Concluído | ⚠ |
| T1 | — | TESTE | Testes unitários QtTest — **cobertura domínio 89% / serviço 90%** (medido 2026-06-05; meta ≥70% cumprida) | Média | F1 | Alta | ✅ Concluído | ✓ |
| T2 | — | TESTE | Análise estática cppcheck + clang-tidy | Média | F1 | Baixa | ✅ Concluído | ✓ |
| T5 | — | TESTE | Scanning de deps (grype presente; ver AUD-SEC-6) | Média | F1 | Baixa | 🟡 Parcial | ⚠ |
| T7 | — | TESTE | Scanning de binário — checksec: Full RELRO·Canary·NX·PIE | Baixa | F1 | Média | ✅ Concluído | ✓ |
| T8 | — | TESTE | Verificação de secrets — gitleaks limpo (wrapper a consertar: AUD-SEC-6) | Alta | F1 | Baixa | ✅ Concluído | ✓ |
| T10 | — | TESTE | Revisão SQL injection — 46 `bindValue`, 0 concatenações | Média | F4 | Média | ✅ Concluído | ✓ |
| T12 | — | TESTE | CVEs (OpenSSL 3.5.5 / SQLite 3.51.2 / Qt 6.11.1 — sem CVE crítico) | Alta | F1 | Baixa | ✅ Concluído | ✓ |
| A1–A5, A7–A9 | — | AUDIT | Descoberta, arquitetura, QA C++, análise estática/dependências (2026-04-24) | Alta | — | Alta | ✅ Concluído | ✓ |
| A6 | — | AUDIT | Cobertura de testes — **desbloqueado**: domínio 89% / serviço 90% / infra ~45% (elevar via AUD-QA-2) | Alta | T1 | Alta | 🟡 Parcial | ⚠ |
| A10 | — | AUDIT | Relatório final 2026-04-24 (score 61/100); novo dossiê 2026-06-05 em `docs/auditoria/` | Crítica | A3–A9 | Alta | ✅ Concluído | ✓ |
| C1–C8 | — | CONTRATO | DIP, interfaces, funções ≤40L, magic numbers, a11y base — confirmados corrigidos 2026-06-05 | Crítica | — | Alta | ✅ Concluído | ✓ |
| N1–N15, H1 | — | BUG | 16 bugs/violações da auditoria 2026-04-24 — **todos confirmados corrigidos** 2026-06-05 | Alta | — | Média | ✅ Concluído | ✓ |
