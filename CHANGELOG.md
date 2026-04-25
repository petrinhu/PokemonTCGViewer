# Changelog

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

Formato: [Keep a Changelog](https://keepachangelog.com/pt-BR/1.0.0/)

---

## Português

### [F26] - 2026-04-25

#### Adicionado
- **Decklist em PDF** (`F26`): exporta o deck do `AbaDeckbuilder` em PDF textual estilo torneio (sem imagens). Gatilho via `QToolButton` "Exportar ▾" com menu (Copiar PTCGL / Salvar PDF…); item PDF desabilitado em deck vazio.
- Cabeçalho do PDF: nome do deck, jogador (campo novo no header), formato detectado (Standard/Expanded/Sem rotação/Indeterminado), data ISO, total/tamanho-alvo e status de validade.
- Corpo agrupado: Pokémon → Supporter → Item → Stadium → Tool → Trainer (outro) → Energy. Sections vazias são omitidas. Ordenação dentro de seção: quantidade desc, nome asc. Marcador `(ACE SPEC)` em itálico para cartas com `subtipo_ace_spec`.
- Persistência: 3 migrations aditivas idempotentes — `Deck.jogador`, `DeckItem.subtipo_trainer` (Supporter/Item/Stadium/Tool/'') e `DeckItem.regulation_mark` (snapshot do mark da carta).
- Função pura `dominio::detectarFormato(const Deck&)` em `regulamentos.h` (Standard/Expanded/Sem rotação/Indeterminado).
- Helper `dominio::resolverSubtipoTrainer(const QStringList&)` extraído para reuso entre `ServicoDeckbuilder` e `ImportadorLimitless` (DRY).
- Renderização via `QTextDocument` + HTML (paginação automática); `Qt6::PrintSupport` linkado apenas em `apresentacao/`.

#### Técnico
- 16 testes novos automatizados:
  - `test_exportador_pdf_decklist.cpp`: 7 casos (deck vazio, agrupamento, ordenação, ACE SPEC, cabeçalho, escape de HTML, Trainer outro).
  - `test_regulamentos.cpp`: 4 casos para `detectarFormato`.
  - `test_repositorio_decks_sqlite.cpp`: 6 casos (round-trip + migrações aditivas para subtipo_trainer/regulation_mark/jogador).
  - `test_validacao_deck.cpp`: 2 casos (snapshot de subtipo_trainer e regulation_mark via `tentarAdicionar`).
  - `test_importador_limitless.cpp`: 1 caso (resolução de subtipo_trainer e regulation_mark via API).
- Build STRICT 0 warnings; suíte completa 16/16 PASS.

### [F25.3] - 2026-04-25

#### Adicionado
- **Regra ACE SPEC** (`F25.3`): apenas 1 carta ACE SPEC por deck, somando todas independentemente do nome (regra oficial do Pokémon TCG). `ServicoDeckbuilder::tentarAdicionar` retorna o novo `ResultadoAdicao::LimiteAceSpecAtingido` quando o deck já tem uma ACE SPEC; `validar` marca todos os IDs envolvidos em `items_acima_limite` e seta `EstadoValidacao::violou_limite_ace_spec`.
- Campo `subtipo_ace_spec` em `DeckItem` (snapshot persistido), com migration aditiva idempotente para a coluna correspondente em `deck_cartas`.
- UI: `QMessageBox` específico no `AbaDeckbuilder` ao bloquear a 2ª ACE SPEC, citando qual ACE SPEC já está no deck; aviso textual "limite de 1 carta ACE SPEC por deck" no header quando a validação detecta a violação (cenário possível em decks importados antigos).
- Importador Limitless agora resolve `subtipo_ace_spec` via API em todos os Trainers (além do `subtipo_basic` em Energy), garantindo integridade da regra após importação.

#### Técnico
- 7 testes novos: 5 em `test_validacao_deck.cpp` (`tentarAdicionarPrimeira/Segunda…`, `deckCom1/2AceSpec…`, `trainerNaoAceSpec…`) e 2 em `test_repositorio_decks_sqlite.cpp` (round-trip da flag e migração aditiva).

### [F25.1] - 2026-04-25

#### Adicionado
- **Motor de Sinergia** (`F25.1`): recomenda cartas para o deck baseado em estatística de co-ocorrência em decks de torneio do Limitless. Usuário marca 1-3 pivots via checkbox na lista do deck (exceto Energias básicas), escolhe formato (Standard/Expanded/Sem filtro) e o painel lateral exibe sugestões com frequência (% de decks) e quantidade típica de cópias.
- Coluna `pivots` no schema SQLite (migration aditiva idempotente; persistência por deck).
- Campo `regulation_mark` em `CartaPokemon`, parseado da Scrydex.
- Botão "Sinergia ▶" no header do `AbaDeckbuilder` com toggle do painel lateral.

#### Técnico
- `IServicoSinergia` em `dominio/`; `ServicoSinergia` em `servico/` com pipeline assíncrono protegido por `enable_shared_from_this` + `weak_ptr`.
- Função pura `parsearDecklistLimitless` extraída para evitar duplicação entre `ImportadorLimitlessHttp` e `RepositorioDecklistsLimitless::baixarDeck`.
- Tabelas hardcoded de regulamento em `dominio/regulamentos.h` (atualização anual com rotação).
- Algoritmo de ranking com peso logarítmico por colocação: `peso(r) = 1 - log2(r)/log2(64)`.

### [0.1.0] - 2026-03-29

#### Adicionado
- Arquitetura 4 camadas (domínio, infraestrutura, serviço, apresentação)
- Integração com APIs TCGdex e Scrydex para busca de cartas
- Integração com Limitless TCG para resultados de torneios
- Cache local SQLite com criptografia AES-256 para chaves de API
- Interface dark/light com sistema de tema Breeze (Light/Dark/Auto)
- Botão de alternância de tema com ícones (sol/lua/ambos)
- Suporte a múltiplas abas com abertura/fechamento
- Tela de detalhes da carta: HP, tipo (com ícones webp), habilidades, ataques
- Separação visual de Habilidades, VSTAR Power e GX Attack
- Filtros de subtipo por chips/pills toggleáveis (EX/ex, Mega, GX, V/VMAX, Single Prizer)
- Filtro aplicado em tempo real ao grid já carregado
- Botão de reload para repetir a última busca
- Fallback de imagem: webp → jpg → png
- Status bar com progresso de carregamento e avisos

---

## English

### [F26] - 2026-04-25

#### Added
- **Decklist PDF export** (`F26`): exports the deck from `AbaDeckbuilder` as a tournament-style textual PDF (no images). Trigger via `QToolButton` "Exportar ▾" with menu (Copiar PTCGL / Salvar PDF…); the PDF action is disabled when the deck is empty.
- PDF header: deck name, player (new header field), detected format (Standard/Expanded/Sem rotação/Indeterminado), ISO date, total/target size, and validity status.
- Grouped body: Pokémon → Supporter → Item → Stadium → Tool → Trainer (other) → Energy. Empty sections are omitted. Within-section sort: quantity desc, name asc. `(ACE SPEC)` italic badge for `subtipo_ace_spec` cards.
- Persistence: 3 additive idempotent migrations — `Deck.jogador`, `DeckItem.subtipo_trainer` (Supporter/Item/Stadium/Tool/''), and `DeckItem.regulation_mark` (card mark snapshot).
- Pure function `dominio::detectarFormato(const Deck&)` in `regulamentos.h` (Standard/Expanded/Sem rotação/Indeterminado).
- Helper `dominio::resolverSubtipoTrainer(const QStringList&)` extracted for reuse across `ServicoDeckbuilder` and `ImportadorLimitless` (DRY).
- Rendering via `QTextDocument` + HTML (automatic pagination); `Qt6::PrintSupport` linked only in `apresentacao/`.

#### Technical
- 16 new automated tests:
  - `test_exportador_pdf_decklist.cpp`: 7 cases (empty deck, grouping, ordering, ACE SPEC, header, HTML escape, Trainer (other)).
  - `test_regulamentos.cpp`: 4 cases for `detectarFormato`.
  - `test_repositorio_decks_sqlite.cpp`: 6 cases (round-trip + additive migrations for subtipo_trainer/regulation_mark/jogador).
  - `test_validacao_deck.cpp`: 2 cases (snapshot of subtipo_trainer and regulation_mark via `tentarAdicionar`).
  - `test_importador_limitless.cpp`: 1 case (resolution of subtipo_trainer and regulation_mark via API).
- STRICT_BUILD: 0 warnings; full suite 16/16 PASS.

### [F25.3] - 2026-04-25

#### Added
- **ACE SPEC rule** (`F25.3`): only 1 ACE SPEC card per deck, summing across all such cards regardless of name (official Pokémon TCG rule). `ServicoDeckbuilder::tentarAdicionar` returns the new `ResultadoAdicao::LimiteAceSpecAtingido` when the deck already has one ACE SPEC; `validar` marks every offending ID in `items_acima_limite` and sets `EstadoValidacao::violou_limite_ace_spec`.
- New `subtipo_ace_spec` field in `DeckItem` (persisted snapshot), with an additive idempotent migration for the matching column in `deck_cartas`.
- UI: dedicated `QMessageBox` in `AbaDeckbuilder` when blocking the 2nd ACE SPEC, naming the existing ACE SPEC; textual header warning "limite de 1 carta ACE SPEC por deck" when validation detects a violation (possible scenario for legacy imported decks).
- Limitless importer now resolves `subtipo_ace_spec` via API across all Trainer cards (in addition to `subtipo_basic` for Energy), ensuring rule integrity after import.

#### Technical
- 7 new tests: 5 in `test_validacao_deck.cpp` (`tentarAdicionarPrimeira/Segunda…`, `deckCom1/2AceSpec…`, `trainerNaoAceSpec…`) and 2 in `test_repositorio_decks_sqlite.cpp` (flag round-trip and additive migration).

### [F25.1] - 2026-04-25

#### Added
- **Synergy engine** (`F25.1`): recommends cards based on co-occurrence statistics across Limitless tournament decks. User marks 1-3 pivots via checkboxes in the deck list (except basic Energies), picks a format (Standard/Expanded/No filter), and the side panel displays suggestions with deck frequency (%) and typical copy count.
- `pivots` column in the SQLite schema (additive idempotent migration; per-deck persistence).
- `regulation_mark` field in `CartaPokemon`, parsed from Scrydex.
- "Synergy ▶" button in `AbaDeckbuilder` header toggling the side panel.

#### Technical
- `IServicoSinergia` in `dominio/`; `ServicoSinergia` in `servico/` with asynchronous pipeline protected by `enable_shared_from_this` + `weak_ptr`.
- Pure function `parsearDecklistLimitless` extracted to avoid duplication between `ImportadorLimitlessHttp` and `RepositorioDecklistsLimitless::baixarDeck`.
- Hardcoded regulation tables in `dominio/regulamentos.h` (yearly update on rotation).
- Ranking algorithm with logarithmic weight per placement: `weight(r) = 1 - log2(r)/log2(64)`.

### [0.1.0] - 2026-03-29

#### Added
- 4-layer architecture (domain, infrastructure, service, presentation)
- TCGdex and Scrydex API integration for card search
- Limitless TCG integration for tournament results
- Local SQLite cache with AES-256 encryption for API keys
- Dark/light UI with Breeze theme system (Light/Dark/Auto)
- Theme toggle button with icons (sun/moon/both)
- Multi-tab support with open/close
- Card detail view: HP, type (with webp icons), abilities, attacks
- Visual separation of Abilities, VSTAR Power, and GX Attacks
- Subtype filter chips (EX/ex, Mega, GX, V/VMAX, Single Prizer)
- Real-time filter applied to already-loaded grid
- Reload button to repeat last search
- Image fallback: webp → jpg → png
- Status bar with loading progress and error/success notices
