# F34 — Reestruturação do sistema de busca em 2 modos

**Data:** 2026-04-26
**Branch alvo:** `feat/f34-busca-2-modos`
**Pré-requisitos:** F14 (filtros pós-busca), F37 (rotação Standard configurável)
**Sub-itens:** F34.1 (busca simples + filtros pós + autocomplete) · F34.2 (busca avançada via dialog)

## Objetivo

Separar a busca em dois caminhos cooperantes:

1. **Busca simples** (caso 80%) — campo único de texto, autocomplete, filtros pós-busca em chips. Permanece como entrada padrão do `AbaPesquisa`.
2. **Busca avançada** — dialog não-modal com formulário rico (tipo, subtipo, tipo elemental, rotação, HP, mais 4 dimensões). Compõe uma query estruturada e dispara a mesma grade da `AbaPesquisa`.

Os dois modos compartilham a grade de resultados, os predicados de filtro client-side e a infra de cache; o que muda é a forma de entrada da consulta.

## Decisões de design (brainstorming 2026-04-26)

| # | Decisão | Escolha | Razão |
|---|---------|---------|-------|
| 1 | Ordem de implementação | F34.1 antes de F34.2 | F34.1 cristaliza predicados reusáveis no F34.2; refatorar duas vezes é desperdício |
| 2 | Onde mora o resultado | Mesma grade da `AbaPesquisa` | Sem aba nova; uma única superfície para depurar; mantém estado familiar |
| 3 | Ergonomia da entrada | Campo único + botão "Avançada…" abrindo dialog `open()` não-modal | Caso 80% intacto; avançado é opt-in |
| 4 | Filtros pós (chips) F34.1 | Adicionar Treinador (Item / Apoiador / Estádio / Equipamento / ACE SPEC) e Energia (Básica / Especial) | Cobre Trainer e Energy que hoje passam por todos os chips; 80% do gap reportado |
| 5 | Autocomplete F34.1 | `QCompleter` populado do cache local com debounce 300 ms | Sem ida à rede; sugestão instantânea; cache já existe |
| 6 | Onde a query é resolvida | Híbrido server + client (ver Mapa de filtros abaixo) | Tcgdex não fala Lucene; scrydex sim; nem todo critério é traduzível |
| 7 | Estrutura da query rica | `dominio::CriteriosBusca` + 2º método `consultarCartasComCriterios` | Mantém `consultarCartas(QString)` opaco do legado; nova interface estruturada |
| 8 | Escopo do MVP F34.2 item 2.6 | **Entram**: tem habilidade · set específico · marca de regulação livre A–Z · raridade. **Saem para F34.3**: peso de recuo · dano de ataque · ano · ilustrador | Entram só os filtros com dados já em `CartaPokemon` e valor real para deck-builder |
| 9 | Filtro de rotação no dialog | 4 modos exclusivos: Standard atual (auto F37) · Expandido · Sem limites · **Personalizado** (chips A–Z multi-select) | Standard cobre 90% dos usos; Expandido/Sem limites são atalhos; Personalizado atende item 2.6 (marca livre) sem virar 4ª seção solta |
| 10 | HP no dialog | `QComboBox(operador) + QSpinBox(0–360, step 10)` | Faixa coberta pelo TCG real; granularidade 10 reflete cards |
| 11 | TDD | Test-first em todos os predicados de `CriteriosBusca` (domínio puro) e no parser Lucene | RFC 2119 + memória do projeto (`feedback_tdd.md`) |
| 12 | Persistência da última query avançada | Não persistir | YAGNI; usuário reabre o dialog vazio para evitar resultado-fantasma |

## Mapa de filtros: server-side vs client-side

| Critério | Resolução | Justificativa |
|----------|-----------|---------------|
| nome (substring) | server (Lucene `name:*X*`) | Já é o caso atual |
| supertipo (Pokémon/Treinador/Energia) | server (`supertype:Pokémon`) | scrydex suporta; reduz payload |
| subtipo Pokémon (EX/Mega/GX/V/...) | client (chip pós-busca) | Mantém comportamento atual; matching por nome+subtipo |
| subtipo Treinador (Item/Apoiador/Estádio/Equipamento/ACE SPEC) | client (chip pós-busca) | Mesma lógica; `subtypes` está em `CartaPokemon::subtipos` |
| subtipo Energia (Básica/Especial) | client (chip pós-busca) | Idem |
| tipo elemental | server (`types:Fire`) | scrydex suporta |
| rotação Standard (janela F37) | server (`regulationMark:H OR I OR J`) | F37 já calcula a janela |
| Expandido | server (`regulationMark:[D TO Z]` ou equivalente) | Lista oficial em `dominio/regulacao.cpp` |
| Sem limites | sem cláusula | Idem |
| Personalizado (marcas A–Z livres) | server (`regulationMark:H OR regulationMark:I ...`) | Mesmo gerador da rotação Standard, mas com lista vinda do usuário |
| HP range | client | Tcgdex/scrydex têm limitações de range em string fields; mais simples client |
| set específico | server (`set.id:swsh3`) | scrydex suporta; populado via combobox |
| raridade | server (`rarity:"Rare Holo"`) | scrydex suporta |
| tem habilidade (sim/não/qualquer) | client | Predicado puro sobre `habilidades.empty()` |

## Arquitetura

```
┌─────────────────────── apresentacao ─────────────────────────┐
│  AbaPesquisa                                                 │
│    ├─ campo_busca + btn_avancada(◇)                          │
│    ├─ chips F34.1 (Pokémon ✦ Treinador ✦ Energia)            │
│    └─ GridCartas                                             │
│         ▲                                                    │
│         │ exibirCartas(filtradas)                            │
│  DialogoBuscaAvancada (open() não-modal)                     │
│    └─ emit aplicar(CriteriosBusca) → AbaPesquisa             │
│                                                              │
└──────────────┬───────────────────────────────────────────────┘
               │
┌──────────────▼─────────── servico ───────────────────────────┐
│  IServicoConsultaCartas                                      │
│    + consultarCartas(QString, callback)            (legado)  │
│    + consultarCartasComCriterios(CriteriosBusca, callback)   │
│                                                              │
│  ServicoConsultaCartas (impl)                                │
│    └─ chama lucene_builder::montar(criterios) → string Lucene│
│       → repositorio->buscarCartas(query, ...)                │
│       └─ filtros client-side aplicados no callback           │
└──────────────┬───────────────────────────────────────────────┘
               │
┌──────────────▼────────── infraestrutura ─────────────────────┐
│  RepositorioCartasScrydex (já entende Lucene)                │
│  RepositorioCartasTcgdex   (fallback, ignora campos Lucene)  │
└──────────────────────────────────────────────────────────────┘

┌────────────────────────── dominio ───────────────────────────┐
│  CriteriosBusca (struct nova)                                │
│    nome · supertipos · subtipos_pokemon · subtipos_trainer   │
│    subtipos_energia · tipos_elementais · rotacao{...}        │
│    hp{operador, valor} · sets · raridades · tem_habilidade   │
│                                                              │
│  filtros_client::aplicar(QVector<Carta>, CriteriosBusca)     │
│  lucene_builder::montar(CriteriosBusca) -> QString           │
│    (puros, headless-testáveis, sem Qt além de QString)       │
└──────────────────────────────────────────────────────────────┘
```

## Componentes novos

### `dominio/criterios_busca.h`
```cpp
namespace dominio {

enum class OperadorHp { MaiorOuIgual, MenorOuIgual, ExatamenteIgual };

enum class FormatoRotacao { StandardAtual, Expandido, SemLimites, Personalizado };

enum class FiltroHabilidade { Qualquer, Tem, NaoTem };

struct CriteriosBusca {
    QString             nome;
    QStringList         supertipos;          // Pokémon, Treinador, Energia
    QStringList         subtipos_pokemon;    // EX, Mega, GX, V, VMAX, VSTAR, SinglePrize
    QStringList         subtipos_trainer;    // Item, Supporter, Stadium, Tool, ACE SPEC
    QStringList         subtipos_energia;    // Basic, Special
    QStringList         tipos_elementais;    // Fire, Water, Grass...
    FormatoRotacao      formato{FormatoRotacao::StandardAtual};
    QStringList         marcas_regulacao;    // só usado quando formato == Personalizado (ex: ["H","I","J"])
    OperadorHp          hp_operador{OperadorHp::MaiorOuIgual};
    int                 hp_valor{0};         // 0 = ignorar HP
    QStringList         sets;                // ids de coleções
    QStringList         raridades;
    FiltroHabilidade    tem_habilidade{FiltroHabilidade::Qualquer};

    [[nodiscard]] bool vazio() const noexcept;
};

} // namespace dominio
```

### `dominio/lucene_builder.{h,cpp}`
- `[[nodiscard]] QString montar(const CriteriosBusca&)`: produz string Lucene combinando os critérios server-side. Função pura, sem dependência de Qt além de `QString`.
- Testes: `tests/dominio/test_lucene_builder.cpp` — cada combinação de critério gera a query esperada.

### `dominio/filtros_client.{h,cpp}`
- `[[nodiscard]] QVector<CartaPokemon> aplicar(const QVector<CartaPokemon>&, const CriteriosBusca&)`: aplica predicados que não foram traduzidos para Lucene (subtipos, HP range, tem habilidade).
- Testes: `tests/dominio/test_filtros_client.cpp`.

### `apresentacao/widgets/dialogo_busca_avancada.{h,cpp}`
- `class DialogoBuscaAvancada : public QDialog` (não-modal, `open()`).
- Layout vertical com `QScrollArea`:
  - Bloco 2.1 — Tipo de carta (3 checkboxes Pokémon/Treinador/Energia)
  - Bloco 2.2 — Subtipo (chips dependentes do tipo selecionado)
  - Bloco 2.3 — Tipo elemental (11 chips, só visível quando Pokémon marcado)
  - Bloco 2.4 — Rotação: 4 radios (Standard atual / Expandido / Sem limites / Personalizado) + label readonly da janela calculada (quando Standard atual). Quando Personalizado, expande linha de chips A–Z (multi-select) abaixo do radio.
  - Bloco 2.5 — HP (combo operador + spin valor)
  - Bloco 2.6 — Set (combobox), raridade (multi-select), tem habilidade (3 radios)
- Rodapé: `[Limpar tudo] [Cancelar] [Aplicar]`.
- Sinal: `aplicar(const dominio::CriteriosBusca&)`.
- `AbaPesquisa::pesquisarComCriterios(criterios)` recebe e dispara `consultarCartasComCriterios`.

### Mudanças em `AbaPesquisa`
- Adicionar botão `[Avançada…]` (`QPushButton#secondary`) no `criarBarraBusca()` à direita do `[⟳]`.
- Adicionar 7 chips em `criarChipsFiltro()`: Item · Apoiador · Estádio · Equipamento · ACE SPEC · Energia Básica · Energia Especial. Reorganizar em 2 linhas (Pokémon/Trainer-Energia) para não estourar largura mínima.
- `QCompleter` no `m_campo_pesquisa` populado pelo cache (`IGerenciadorCache::listarNomesConhecidos()` — método novo).
- `aplicarFiltros()` passa a delegar para `dominio::filtros_client::aplicar(...)`.

### Extensão de `IServicoConsultaCartas`
```cpp
virtual void consultarCartasComCriterios(
    const dominio::CriteriosBusca& criterios,
    std::function<void(QVector<CartaPokemon>, QString erro)> callback
) = 0;
```
Implementação em `ServicoConsultaCartas`: monta Lucene via `lucene_builder`, chama `repositorio->buscarCartas(query, ...)`, no callback aplica `filtros_client::aplicar` antes de devolver.

### Extensão de `IGerenciadorCache`
```cpp
[[nodiscard]] virtual QStringList listarNomesConhecidos() const = 0;
```
Implementação em `GerenciadorCacheCartas`: `SELECT DISTINCT nome FROM cartas ORDER BY nome` (cache já é SQLite).

## Fluxo do usuário

### Busca simples (F34.1)
1. Usuário digita "char" no campo. `QCompleter` mostra "Charizard, Charizard ex, Charcadet…" do cache local (debounce 300ms).
2. Usuário pressiona Enter. `consultarCartas("char")` dispara como hoje.
3. Resultado preenche grade. Chips de Pokémon/Trainer/Energy ficam disponíveis para refinar.
4. Toggle de chip → `filtros_client::aplicar` → grade atualiza sem nova request.

### Busca avançada (F34.2)
1. Usuário clica `[Avançada…]`. `DialogoBuscaAvancada::open()` (não-modal — aba continua interativa).
2. Marca "Pokémon" + "Fogo" em 2.3 + "Standard atual" em 2.4 + HP ≥ 200.
3. Clica `[Aplicar]`. Dialog emite `aplicar(criterios)` e fecha.
4. `AbaPesquisa::pesquisarComCriterios(criterios)`:
   - `lucene_builder::montar(criterios)` → `name:* AND supertype:Pokémon AND types:Fire AND (regulationMark:H OR regulationMark:I OR regulationMark:J)`
   - `repositorio->buscarCartas(query, ...)`
   - No callback: `filtros_client::aplicar(resultado, criterios)` aplica HP ≥ 200
   - `m_grid->exibirCartas(filtradas)`
5. Chips F34.1 continuam funcionais sobre o resultado avançado (refino adicional).

## Erros e edge cases

- **Critério vazio**: `CriteriosBusca::vazio()` retorna true → `consultarCartasComCriterios` retorna `{}` com mensagem "Nenhum critério selecionado." em vez de bater na rede.
- **Tcgdex não suporta Lucene**: `RepositorioCartasComposto` tenta scrydex primeiro com a query Lucene; tcgdex é fallback que ignora os operadores e cai em busca por nome. Comportamento aceitável; já é o status quo.
- **HP = 0 com operador "Maior ou igual"**: significa "qualquer HP" → predicado retorna sempre true (não filtra).
- **Mudança de rotação durante busca em vôo**: `Notificador::janelaMudou` não interrompe; próxima busca usa o novo valor. Não há cache de query.
- **Dialog reaberto**: campos sempre limpos (decisão #12). Sem persistência por sessão.
- **Tipo elemental sem "Pokémon" marcado em 2.1**: chips de tipo ficam disabled; ao desmarcar Pokémon depois de marcar tipos, tipos selecionados são limpos automaticamente.

## Testes

### Domínio (headless, QtTest puro)
- `test_criterios_busca_vazio.cpp` — `vazio()` em todas as combinações relevantes.
- `test_lucene_builder.cpp` — 1 teste por critério + combinações canônicas (10–15 casos).
- `test_filtros_client.cpp` — predicados de subtipo (Trainer/Energia), HP range, tem habilidade (8–12 casos).

### Serviço
- `test_servico_consulta_criterios.cpp` — mock de `IRepositorioCartas`: serviço chama `buscarCartas(query)` com a string esperada, aplica filtros client e devolve resultado correto.

### Apresentação
- `test_dialogo_busca_avancada.cpp` — toggling de checkboxes, sinal `aplicar` carrega `CriteriosBusca` correto, "Limpar tudo" zera, dependência tipo→subtipo→elemental.
- `test_aba_pesquisa_completer.cpp` — completer popula do cache mockado; debounce; chips novos refletem em `aplicarFiltros`.

## O que NÃO entra (parqueado para F34.3 ou nunca)

- Peso de recuo (filtro), dano de ataque (intervalo), ano de lançamento, ilustrador.
- Persistência da última query avançada entre sessões.
- "Histórico de buscas" — fora do escopo de F34.
- Server-side de subtipos: scrydex suporta `subtypes:` mas a normalização é frágil entre eras (ex: "Pokémon ex" vs "EX"); manter client-side é mais robusto.

## Sequência de implementação

1. **F34.1** — branch `feat/f34-1-busca-simples-filtros`
   - 1.1 `CriteriosBusca` minimalista (só campos usados pelos chips) + `filtros_client::aplicar` + testes
   - 1.2 Adicionar 7 chips em `AbaPesquisa::criarChipsFiltro` + `aplicarFiltros` delega para `filtros_client`
   - 1.3 `IGerenciadorCache::listarNomesConhecidos()` + impl SQLite
   - 1.4 `QCompleter` no campo + debounce + teste
2. **F34.2** — branch `feat/f34-2-busca-avancada`
   - 2.1 Expandir `CriteriosBusca` com todos os campos avançados
   - 2.2 `lucene_builder::montar` + testes
   - 2.3 `IServicoConsultaCartas::consultarCartasComCriterios` + impl
   - 2.4 `DialogoBuscaAvancada` widget + testes
   - 2.5 `AbaPesquisa::pesquisarComCriterios` + integração com botão `[Avançada…]`
   - 2.6 Filtro de rotação observa `Notificador::janelaMudou` quando dialog está aberto

## Aceite

- F34.1: chips de Trainer/Energia funcionam pós-busca; autocomplete sugere do cache em ≤300ms.
- F34.2: dialog cobre 2.1–2.5 + (tem habilidade · set · marcas livres · raridade); query composta com 4+ critérios retorna resultado coerente; rotação Standard usa janela atual de F37.
- Build estrito (`-DSTRICT_BUILD=ON`) passa 0/0.
- Cobertura de `dominio/` ≥80% nos novos arquivos (testes headless).
- Sem `setStyleSheet` com cor hardcoded; sem inclusão `apresentacao → infraestrutura`.
