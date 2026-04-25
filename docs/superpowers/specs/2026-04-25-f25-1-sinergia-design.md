# F25.1 — Sinergia (motor de sugestões baseado em torneios)

**Data:** 2026-04-25
**Branch alvo:** `feat/f25-1-sinergia`
**Pré-requisitos:** F25 (Deckbuilder MVP), F27 (scraping Limitless)

## Objetivo

Recomendar cartas para o deck que está sendo montado, com base em estatística de co-ocorrência em decks reais de torneios. O usuário marca 1-3 cartas como "pivots" (núcleo da estratégia), o motor consulta o Limitless TCG, baixa decks de torneio que contêm todos os pivots juntos, agrega frequência ponderada por colocação e exibe as cartas mais associadas. Filtro de formato (Standard/Expanded/Sem filtro) garante que recomendações respeitem regulação atual.

## Decisões de design (brainstorming 2026-04-25)

| # | Decisão | Escolha | Razão |
|---|---|---|---|
| 1 | Gatilho do motor | Sob demanda via botão no AbaDeckbuilder | Controle de quando bater na rede; permite usar deck inteiro como contexto |
| 2 | Entrada do motor | Sub-conjunto de 1-3 pivots (interseção) | Sinal mais nichado; usuário diz qual é o núcleo |
| 3 | Tamanho da amostra | Top 30 por colocação | Sinal estatístico estável; custo previsível; privilegia decks competitivos |
| 4 | Filtro de regulação | Combobox Standard/Expanded/Sem filtro | Standard cobre maioria; Expanded existe; YAGNI vs JSON externo |
| 5 | Cache | Apenas HTTP existente (TTL 7d) | Re-parsear é barato; persistir resultado é otimização prematura |
| 6 | UI | Painel lateral colapsável à direita do AbaDeckbuilder | Deck e sugestões visíveis simultaneamente; padrão IDE |
| 7 | Marcação de pivots | Checkbox em todas as cartas exceto Energia básica | Trainer-stadium e Energias especiais também são pivots válidos |
| 8 | Critério de ranking | Score ponderado por colocação + exibe % e × cópias | Privilegia decks vencedores duas vezes (filtro + peso); usuário sabe quantas comprar |
| 9 | Interação com sugestão | Clique → popover (mesmo padrão da busca/strip) | Consistência; evita add acidental |
| 10 | Persistência de pivots | Coluna SQLite no schema do deck | Pivots são parte da identidade do deck; reabertura preserva |

## Fluxo do usuário

1. Usuário abre deck no AbaDeckbuilder. Painel da Sinergia (lateral direito) está colapsado por padrão.
2. Marca checkbox de 1-3 cartas não-Energia-básica na lista do deck. A 4ª tentativa de marcação é bloqueada (checkboxes não-marcados ficam disabled até desmarcar um existente).
3. Expande o painel da Sinergia (botão "Sinergia ▶" no header). Escolhe formato no combobox (Standard default).
4. Clica "Sugerir cartas". Painel mostra QProgressBar indeterminada e texto "Analisando até 30 decks...".
5. Motor:
   - Para cada pivot: `IRepositorioResultados::buscarResultadosPorCarta(nome, limite=80)` (amostra ampla)
   - Calcula interseção dos `deck_id` entre as listas; ordena por `colocacao` ASC; mantém top-30
   - `IRepositorioResultados::baixarDeck(deck_id)` para cada (paralelismo máx 4)
   - Agrega: para cada `(set_ptcgo, numero)` único nos decks, soma score ponderado e cópias
   - Enriquece via `IServicoConsultaCartas::consultarCartaPorId` (URLs, regulation_mark, metadados)
   - Filtra por formato; aplica threshold; ordena por score; top-N
6. Painel renderiza top-N sugestões: mini-imagem, nome, "X% · Y× típico".
7. Clique em sugestão → `PopoverCarta` (já existente) → botão "+" adiciona ao deck.
8. Pivots marcados persistem no deck (coluna SQLite). Reabertura preserva.

## Arquitetura nas 4 camadas

### `dominio/`

**Entidades novas:**

```cpp
// entidades/formato_legal.h
namespace dominio {
enum class FormatoLegal { Standard, Expanded, SemFiltro };
}

// entidades/parametros_sinergia.h
namespace dominio {
struct ParametrosSinergia {
    QStringList   carta_ids_pivots;      // 1-3 carta_id_api
    FormatoLegal  formato{FormatoLegal::Standard};
    int           amostra_alvo{30};
    double        threshold_min{0.30};   // 30% dos decks
    int           top_n{30};
};
}

// entidades/sugestao_sinergia.h
namespace dominio {
struct SugestaoSinergia {
    CartaPokemon carta;            // já enriquecida (URL, regulation_mark)
    double       score;            // 0-1, ponderado por colocação
    double       freq_decks;       // 0-1, % decks-amostra que a contêm
    double       copias_medio;     // ex: 3.2
};
}

// entidades/regulamentos.h (header puro com sets hardcoded)
namespace dominio {
inline const QSet<QString> REG_MARKS_STANDARD_2026 = { "G", "H", "I" };
inline const QSet<QString> REG_MARKS_EXPANDED      = { "B","C","D","E","F","G","H","I" };
inline const QSet<QString> BANS_STANDARD_2026      = { /* preencher conforme bans oficiais */ };

const QSet<QString>& regMarksParaFormato(FormatoLegal f);
const QSet<QString>& bansParaFormato(FormatoLegal f);
}
```

**Entidades estendidas:**

- `CartaPokemon` ganha `QString regulation_mark` (campo opcional, vazio se desconhecido).
- `Deck` ganha `QStringList pivots` (lista de `carta_id_api`).

**Interfaces novas/estendidas:**

```cpp
// interfaces/i_servico_sinergia.h
namespace dominio {
class IServicoSinergia {
public:
    virtual ~IServicoSinergia() = default;
    virtual void sugerir(
        const ParametrosSinergia& parametros,
        std::function<void(QVector<SugestaoSinergia> sugestoes, QString erro)> callback
    ) = 0;
};
}

// interfaces/i_repositorio_resultados.h (estendido)
namespace dominio {
class IRepositorioResultados {
public:
    virtual void buscarResultadosPorCarta(...) = 0;  // já existia

    // NOVO: baixa decklist completa por id Limitless
    virtual void baixarDeck(
        const QString& deck_id,
        std::function<void(Deck deck, QString erro)> callback
    ) = 0;
};
}
```

### `servico/`

`servico_sinergia.cpp` — implementa `IServicoSinergia`. Orquestração:

1. Resolve cartas-pivot via `IRepositorioCartas`/cache (precisa de `nome` para chamar `buscarResultadosPorCarta`).
2. Para cada pivot, dispara `buscarResultadosPorCarta(nome, limite=80)`. Aguarda todos os callbacks.
3. Computa interseção de `deck_id` entre as listas de resultados; ordena por `colocacao` (asc); mantém top-30.
4. Para cada `deck_id`, dispara `baixarDeck`. Paralelismo limitado a 4 simultâneos via fila interna. Aguarda todos.
5. Filtra ruído: ignora decks que falharam no download (`erro` não-vazio); registra contagem de sucessos.
6. Agrega: dicionário `(set_ptcgo, numero) → { soma_score_ponderado, soma_cópias, contagem_decks }`.
7. Filtra cartas-pivot e Energias básicas do agregado.
8. Para cada carta agregada, busca `CartaPokemon` enriquecida via `IServicoConsultaCartas::consultarCartaPorId` (precisa converter `set_ptcgo+numero` → id Scrydex via `set.ptcgoCode:X number:Y` lookup; Lucene query existente).
9. Filtra por `regulation_mark` conforme formato. Aplica threshold (`freq_decks ≥ 0.30`).
10. Ordena por score desc. Aplica `top_n`. Callback com `QVector<SugestaoSinergia>`.

**Erros propagados ao callback:**
- "Falha ao consultar Limitless: <msg>" — qualquer pivot falhou em `buscarResultadosPorCarta`.
- "Não encontrei o pivot '<nome>' em torneios indexados." — pivot retornou lista vazia.
- "Nenhum deck de torneio contém esses pivots juntos." — interseção vazia.
- "Nenhuma carta legal em \<formato\> apareceu junto desses pivots." — filtro de formato esgotou.
- "Nenhuma carta acima do limite mínimo." — threshold esgotou.

Contagem de decks efetivamente usados (após exclusão de falhas) é registrada via `qDebug`. UI v1 não exibe esse número — apenas o resultado.

### `infraestrutura/`

- `RepositorioDecklistsLimitless` — adicionar `baixarDeck(deck_id, callback)` que executa o mesmo fluxo de `ImportadorLimitlessHttp::importar` (HTML `/decks/list/{id}` → parsing já implementado lá). Refator: extrair função pura `parsearDecklistHtml(html) → Deck` em arquivo compartilhado para evitar duplicação.
- `RepositorioCartasScrydex` — parsing de `regulationMark` no JSON de cada carta (campo provavelmente `regulationMark` ou `legalities`). Atualizar testes correspondentes.
- `RepositorioDecksSqlite` — migration aditiva idempotente:
  ```cpp
  // verifica via PRAGMA table_info; se 'pivots' não existe, executa ALTER
  ALTER TABLE decks ADD COLUMN pivots TEXT DEFAULT '';
  ```
  - Serialização: `QStringList::join(",")` na escrita; `QString::split(",", Qt::SkipEmptyParts)` na leitura.
- `regulamentos.cpp` — implementação de `regMarksParaFormato` e `bansParaFormato` (switch sobre `FormatoLegal`).

### `apresentacao/`

- `widgets/painel_sinergia.h/.cpp` (NOVO):
  - Header: título "Sinergia — sugestões"
  - Combobox formato: "Standard" / "Expanded" / "Sem filtro"
  - Label contador: "Pivots: N/3 marcados"
  - Botão "Sugerir cartas" (desabilitado se N=0)
  - Container central: stack de estados (vazio, loading, erro, resultados)
    - Vazio: QLabel "Marque 1-3 cartas no deck para ver sugestões."
    - Loading: QProgressBar indeterminada + QLabel "Analisando até 30 decks..."
    - Erro: QLabel com mensagem específica do callback
    - Resultados: QListView com delegate custom (mini-imagem 60×84 + nome + "X% · Y× típico")
  - API pública para testes:
    - `simularSugerir()` — bypassa botão
    - `sugestoes()` — retorna lista atual
    - `estado()` — enum {Vazio, Carregando, Erro, Resultados}
- `widgets/painel_lista_deck.cpp` — adicionar QCheckBox em cada linha exceto Energia básica:
  - Visibilidade: `it.subtipo_basic && it.supertipo == "Energy"` → sem checkbox; resto → com.
  - Sinal `pivotsAlterados(QStringList)` emitido ao alternar checkbox.
  - Ao receber `setPivots(QStringList)`, sincroniza estado dos checkboxes.
  - Limite de 3: ao marcar 3 pivots, demais checkboxes não-marcados ficam disabled (até desmarcar um).
- `widgets/aba_deckbuilder.cpp`:
  - QSplitter horizontal: `[busca | lista_deck | painel_sinergia]`. Painel Sinergia oculto por padrão (largura 0).
  - Botão "Sinergia ▶" no header alterna visibilidade.
  - Conecta `painel_lista_deck::pivotsAlterados` → `m_deck.pivots` → `agendarSave()` → `painel_sinergia::setPivots()`.
  - Construtor recebe `IServicoSinergia` injetado.
- Reuso integral de `PopoverCarta` para clique em sugestão.

## Algoritmo de ranking

Para cada deck-amostra com colocação `r` (1-based, 1 = vencedor):

```
peso(r) = max(0, 1 - log2(r) / log2(64))
```

Tabela de referência: 1º=1.00, 2º=0.83, 4º=0.67, 8º=0.50, 16º=0.33, 32º=0.17, 64º=0.0.

Para cada carta única `c` que aparece em algum deck-amostra:

```
score(c)         = Σ peso(r) * 1[c ∈ deck_r]    / Σ peso(r) sobre todos amostrados
freq_decks(c)    = Σ 1[c ∈ deck_r]              / N
copias_medio(c)  = Σ qtd(c, r) sobre decks com c / contagem desses decks
```

Filtros sequenciais (após agregação):
1. Excluir cartas-pivot e Energias básicas.
2. `freq_decks(c) >= threshold_min` (default 0.30).
3. Filtro de formato (regulation_mark + bans).

Ordenação: `score(c)` decrescente. Aplica `top_n` (default 30).

## Tratamento de erros

| Cenário | Comportamento |
|---|---|
| Falha HTTP em `buscarResultadosPorCarta` para algum pivot | Aborta. Painel mostra "Falha ao consultar Limitless: \<msg\>". Pivots permanecem. |
| Pivot sem aparições no Limitless | Aborta. "Não encontrei o pivot '\<nome\>' em torneios indexados." |
| Interseção vazia | "Nenhum deck de torneio contém esses pivots juntos. Reduza o número de pivots ou troque a combinação." |
| `baixarDeck` falha em parte das amostras | Ignora silenciosamente; log via qDebug. UI mostra resultado normal. |
| Filtro de formato deixa lista vazia | "Nenhuma carta legal em \<formato\> apareceu junto desses pivots. Tente 'Sem filtro'." |
| Carta sem `regulation_mark` no cache (vazio) | Standard/Expanded: descarta (conservador). SemFiltro: mantém. |
| Threshold deixa lista vazia | "Nenhuma carta acima do limite mínimo (30% dos decks)." |
| Cache HTTP corrompido | `IClienteHttp` re-fetch normal; usuário não vê erro. |

## Migration & schema SQLite

```sql
-- aditivo, idempotente (verificar via PRAGMA table_info)
ALTER TABLE decks ADD COLUMN pivots TEXT DEFAULT '';
```

`pivots` armazena `carta_id_api` separados por vírgula. Vazio = sem pivots.

## Testes

### `servico/test_servico_sinergia.cpp` (QTEST_APPLESS_MAIN, fakes)

- `rankingPorScorePonderadoColocacao` — 3 decks fake (1º, 8º, 32º), verifica ordem do score
- `pesoColocacaoConferePerfilLogaritmico` — 1º=1.0, 8º=0.5, 64º=0.0 (tolerância 0.01)
- `thresholdDescartaCartasComBaixaFrequencia` — carta em 1/30 decks com threshold 0.30 → fora
- `intersecaoVaziaRetornaErro` — 2 pivots sem deck em comum → callback erro
- `pivotSemAparicoesRetornaErro` — pivot único sem resultados → callback erro
- `cartasPivotSaoExcluidasDoResultado` — pivots não aparecem na lista de sugestões
- `energiasBasicasSaoExcluidasDoResultado` — qualquer energia básica filtrada
- `filtroStandardOcultaCartasDeRegMarkAntigo` — carta com mark "E" filtrada em Standard
- `filtroExpandedAceitaMarksDeBaC` — carta com mark "B" mantida em Expanded
- `filtroSemFiltroAceitaTudo` — carta com mark vazio mantida em SemFiltro
- `bansEspecificosSaoFiltrados` — carta legal por mark mas no `BANS_STANDARD` é filtrada
- `copiasMedioCalculadoSomenteEntreDecksComACarta` — média não conta decks sem a carta
- `falhaParcialDownloadSeguiComRestantes` — 5 de 30 decks falham, motor agrega os 25 restantes

### `infraestrutura/`

- `test_repositorio_decklists_limitless.cpp`:
  - `baixarDeckRetornaItensComSetENumero` — fixture HTML do Limitless, valida parsing
- `test_repositorio_cartas_scrydex.cpp`:
  - `parsingExtraiRegulationMark` — fixture JSON Scrydex com `regulationMark`
- `test_repositorio_decks_sqlite.cpp`:
  - `migrationAditivaIdempotenteAdicionaColunaPivots`
  - `pivotsSerializamComoCsvNoSqlite`
  - `pivotsRoundTripPreservaOrdem`

### `apresentacao/`

- `test_painel_sinergia.cpp` (QTEST_MAIN):
  - `estadoVazioSemPivots` — painel inicia com mensagem
  - `botaoSugerirDesabilitadoSemPivots`
  - `botaoSugerirHabilitadoCom1OuMaisPivots`
  - `comboboxFormatoTrocaParametroPassadoAoServico`
  - `listaSugestoesRenderizadasComFreqEcopias` — texto "87% · 4× típico"
  - `cliqueAbrePopover` — clique em sugestão dispara `PopoverCarta::abrir(...)` (spy)
  - `estadoErroExibeMensagem`
- `test_aba_deckbuilder.cpp` adicional:
  - `checkboxPivotPersisteNoDeckSqlite` — alternar checkbox + reabrir AbaDeckbuilder mantém estado
  - `marcar4oPivotDesabilitaOutrosNaoMarcados`
  - `energiaBasicaNaoTemCheckbox`
  - `botaoSugerirChamaServicoComPivotsCorretos` — fake serviço captura `ParametrosSinergia`

## Não-objetivos (escopo v1)

- Ranking adaptativo / aprendizado de máquina.
- Sugestão automática de pivots ("você quis dizer Dragapult ex?").
- Comparação entre formatos (mostrar mesma carta em Standard vs Expanded).
- Cache persistido de resultados agregados (TTL no SQLite).
- Configuração de pesos pelo usuário (sliders de threshold, paralelismo).
- "Lift" (raridade relativa vs meta).
- Filtros adicionais (cor/tipo de Pokémon, supertipo, custo de retirada).

## Riscos & mitigação

| Risco | Mitigação |
|---|---|
| Limitless muda HTML e parsing quebra | Tests com fixture HTML versionada; falha graceful (log + erro UI) |
| API Scrydex não expõe `regulationMark` | Fallback: derivar mark a partir de `colecao_ptcgo` via tabela hardcoded em `regulamentos.h` |
| Paralelismo de 4 fetches estoura limite do Limitless | Configurável; default conservador (4); cache de 7d ameniza |
| Lookup `set.ptcgoCode:X number:Y` falha em coleções obscuras | Sugestão é descartada com log; resto segue |
| 30 decks levam tempo perceptível com cache frio | Progress bar; usuário pode cancelar (Esc fecha painel = aborta callback) |
