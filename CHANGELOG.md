# Changelog

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

Formato: [Keep a Changelog](https://keepachangelog.com/pt-BR/1.0.0/)

---

## Português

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
