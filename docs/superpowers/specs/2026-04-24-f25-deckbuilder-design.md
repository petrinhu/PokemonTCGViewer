# F25 — Deckbuilder · Design

> Spec MVP do Deckbuilder. Resultado da sessão de brainstorming em 2026-04-24.

## Resumo

O Deckbuilder permite ao usuário criar, editar, salvar localmente, exportar e
importar decks de 60 cartas do Pokémon TCG, dentro do mesmo aplicativo
desktop Qt6. Cobre o ciclo prático de "monto deck → exporto pra PTCGL → jogo".
Análise de meta (recomendação de cartas com base em torneios) **não** entra no
F25 — fica em F25.1 com brainstorming dedicado.

## Escopo

### Inclui (MVP)

- Criar / renomear / duplicar / deletar **múltiplos decks nomeados**
  persistidos em SQLite.
- Editar deck adicionando/removendo cartas via popover, com regra de
  ≤ 4 cópias por carta (energia básica isenta).
- Validação visual e não-bloqueante de 60 cartas totais.
- **Exportar** deck como texto no formato oficial PTCGL.
- **Importar** deck colando texto no formato PTCGL.
- Auto-save debounced (500 ms) — sem botão Salvar e sem estado "modificado".

### Não inclui

- **Reserva / motor de sinergia** baseado em frequência de cartas em
  decklists de torneios — entra como F25.1 com spec próprio.
- **Importação direta do Limitless** por URL/ID de deck — entra como
  F25.2 (pode reutilizar a mesma camada de import textual).
- Validação por **formato competitivo** (Standard/Expanded com cutoff de
  coleções) — entra como F25.3 quando houver decisão sobre fonte da
  rotação.
- Drag-and-drop entre painéis — adicionar carta é via clique no popover
  (F2). Drag-and-drop pode entrar depois sem refazer F2.

## Arquitetura

Tudo respeita CONTRACT.md §5.3 (4 camadas, dependências dirigidas
`apresentacao → servico → dominio ← infraestrutura`).

```
dominio/
  entidades/
    deck.h                          struct Deck { id, nome, criado_em, atualizado_em, itens[] }
    deck_item.h                     struct DeckItem { carta_id_api, nome, set_ptcgo,
                                                       numero, supertipo, subtipo_basic, quantidade }
    estado_validacao_deck.h         struct EstadoValidacao { total, items_acima_limite[], completo, valido }
  interfaces/
    i_repositorio_decks.h           CRUD + listar
    i_servico_deckbuilder.h         tentarAdicionar / remover / validar
    i_serializador_ptcgl.h          emitir(deck) + parsear(texto) com Result

servico/
  servico_deckbuilder.cpp           regras: 4-cópias, energia básica, agregação por categoria
  serializador_ptcgl.cpp            parser+emissor PTCGL puros (sem rede, sem Qt::Widgets)

infraestrutura/
  repositorios/
    repositorio_decks_sqlite.cpp    tabelas decks + deck_cartas, mesma DB do cache de cartas

apresentacao/
  widgets/
    aba_decks.h/cpp                 hub: lista, criar, importar, ações por linha
    aba_deckbuilder.h/cpp           editor: header (nome+validade+exportar) + 2 painéis
    painel_lista_deck.h/cpp         lista textual em monospace agrupada por categoria
    strip_cartas_deck.h/cpp         faixa horizontal de imagens com badge de quantidade
    popover_carta.h/cpp             popover: imagem grande + stats + +/- + indicador de limite
```

**Princípios**:

- `Deck`, `DeckItem`, `EstadoValidacao` em `dominio/` são structs puros.
  Sem `Q*Widget`, sem `QPixmap`, sem `QObject`. Permite teste com
  `QTEST_APPLESS_MAIN`.
- `IRepositorioDecks` e `IServicoDeckbuilder` viabilizam fakes nos
  testes da camada de UI (segue padrão F29: `IClienteHttp`,
  `IServicoConsultaCartas`).
- `SerializadorPtcgl` é puro C++/QString — testável sem rede e sem
  banco.
- `AbaDecks` (hub) e `AbaDeckbuilder` (editor) são abas independentes
  do `QTabWidget` existente. Cada deck aberto é uma instância isolada
  de `AbaDeckbuilder`.

## Componentes (resumo)

| Componente | Responsabilidade | Depende de |
| :--- | :--- | :--- |
| `ServicoDeckbuilder` | Validar regras de adição (4-max, ilimitado para básica), validar 60-total | `IRepositorioDecks` |
| `SerializadorPtcgl` | Emitir e parsear texto PTCGL oficial | nada além de QString |
| `RepositorioDecksSqlite` | Persistência em SQLite com `CREATE IF NOT EXISTS` no startup | `GerenciadorBancoDados` existente |
| `AbaDecks` | Hub: lista de decks + ações (Novo/Importar/Abrir/Duplicar/Deletar/Exportar) | `IServicoDeckbuilder`, `IRepositorioDecks` |
| `AbaDeckbuilder` | Editor de um deck específico; auto-save debounced | `IServicoDeckbuilder`, `IRepositorioCartas`, `IClienteHttp`, `IGerenciadorCache` |
| `PainelListaDeck` | Lista textual em monospace, agrupada Pokémon/Trainer/Energy | `Deck` |
| `StripCartasDeck` | Galeria horizontal das cartas com badge de quantidade | `Deck`, `IGerenciadorCache` |
| `PopoverCarta` | Imagem grande + stats + botões `+ Adicionar (N/4)` / `−` | `CartaPokemon` |

## Fluxo de dados

### Criar deck
`AbaDecks` → "+ Novo deck" → cria `Deck{id=uuid, nome="Deck novo"}` em SQLite
via `RepositorioDecksSqlite::criar()` → abre nova `AbaDeckbuilder(deck.id)`.

### Adicionar carta (F2)
Hover/clique no grid de busca abre `PopoverCarta` com imagem grande +
stats + botões `+ Adicionar` / `− Remover` (último cinza se quantidade=0).

Clique em `+`:
1. `AbaDeckbuilder::adicionarCarta(carta)` chama `ServicoDeckbuilder::tentarAdicionar(carta, deck)`.
2. Se `quantidade(carta) ≥ 4` e **não** é energia básica
   (`supertipo == "Energy" && subtipos.contains("Basic")`), serviço
   retorna `LimiteAtingido` → popover mostra `× máximo (4× já no deck)`.
   Sem mudança no estado.
3. Caso contrário, `+1` no `DeckItem` (cria se ainda não existe). Retorna
   `Ok{novo_total}`.
4. Auto-save: timer de 500 ms com debounce → `RepositorioDecksSqlite::atualizar(deck)`.

### Remover
Mesmo `PopoverCarta` na lista textual e no strip. `−` chama
`ServicoDeckbuilder::remover(carta)`; `quantidade=0` remove o
`DeckItem`. Auto-save igual.

### Trocar de deck
Outra `AbaDeckbuilder` carrega via `RepositorioDecksSqlite::buscar(id)` →
preenche `m_deck` → renderiza lista + strip. Cada aba é stateful e
isolada.

### Exportar
Botão na barra do editor → `SerializadorPtcgl::emitir(deck)` retorna
`QString` no formato oficial. `QClipboard::setText` + arquivo opcional
via `QFileDialog`.

### Importar
Botão "Importar texto" no `AbaDecks` → diálogo com `QPlainTextEdit` →
`SerializadorPtcgl::parsear(texto)` retorna `Result<Deck, ErroParse>`.
Erro mostra a linha com falha. Sucesso cria deck novo via repositório
e abre na editor. **Não depende da pokemontcg.io estar online** —
o `Deck` resultante já tem snapshot completo dos itens.

### Validação 60
`ServicoDeckbuilder::validar(deck)` retorna `EstadoValidacao` com:
- `total: int`
- `items_acima_limite: QStringList` (ids das cartas com >4 e não-básicas)
- `completo: bool` (total == 60)
- `valido: bool` (completo && items_acima_limite.isEmpty())

UI usa para colorir o header:
- `60/60 ✓` verde quando válido,
- `58/60 ⚠` amarelo quando incompleto sem violação de limite,
- `5× Pikachu ⚠` vermelho quando há violação.

**Não bloqueia save.** Bloqueia apenas Export e Import-de-volta-válido
(mensagem clara explicando o motivo).

## Schema SQL e dados em disco

Reaproveita o arquivo SQLite existente (`GerenciadorBancoDados`).

```sql
CREATE TABLE IF NOT EXISTS decks (
    id              TEXT PRIMARY KEY,         -- UUID v4 gerado no app
    nome            TEXT NOT NULL,
    criado_em       INTEGER NOT NULL,         -- unix epoch (ms)
    atualizado_em   INTEGER NOT NULL          -- unix epoch (ms)
);

CREATE TABLE IF NOT EXISTS deck_cartas (
    deck_id         TEXT NOT NULL,
    carta_id_api    TEXT NOT NULL,            -- "sv1-25"
    nome            TEXT NOT NULL,            -- snapshot
    set_ptcgo       TEXT NOT NULL,            -- snapshot, ex: "PAL"
    numero          TEXT NOT NULL,            -- snapshot, ex: "191"
    supertipo       TEXT NOT NULL,            -- snapshot
    subtipo_basic   INTEGER NOT NULL DEFAULT 0,
    quantidade      INTEGER NOT NULL,
    PRIMARY KEY (deck_id, carta_id_api),
    FOREIGN KEY (deck_id) REFERENCES decks(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_deck_cartas_deck ON deck_cartas(deck_id);
```

**Notas**:
- `carta_id_api` na PK composta dá idempotência: adicionar Pikachu duas
  vezes vira `quantidade=2`, não duas linhas.
- `nome / set_ptcgo / numero` são snapshot — exporta PTCGL sem cache da
  pokemontcg.io.
- `supertipo / subtipo_basic` snapshot — agrupa por categoria e valida
  regra de 4 sem rebuscar a carta.
- `ON DELETE CASCADE` exige `PRAGMA foreign_keys=ON` (já configurado em
  `GerenciadorBancoDados`).
- Sem coluna de imagem; resolução é lazy via `carta_id_api` no cache de
  imagens existente. Cache vazio mostra placeholder + dispara fetch.
- Migration: `GerenciadorBancoDados` ganha `migrar()` que executa os
  `CREATE IF NOT EXISTS` no startup. Idempotente.
- Concorrência: tudo na UI thread; auto-save debounced é uma operação
  por janela de 500 ms.
- Tamanho: deck competitivo de 60 cartas ≈ 30 linhas × ~120 bytes ≈
  3.6 KB. Não-relevante.

## Formato de export/import (PTCGL oficial)

```
Pokémon: 14
4 Pikachu ex PAL 191
3 Mew ex MEW 161
2 Budew PRE 4

Trainer: 36
4 Iono PAL 91
4 Boss's Orders PAL 9
...

Energy: 10
10 Lightning Energy SVE 8

Total Cards: 60
```

- Categorias `Pokémon: N`, `Trainer: N`, `Energy: N` separadas por linha em branco.
- Linha: `qtd nome SET número` (set vem antes do número).
- Energias básicas usam o set `SVE` (Scarlet & Violet Energies).
- Rodapé `Total Cards: N`.
- Codificação UTF-8 (preserva `é` em "Pokémon" e `'` em "Boss's").

Parser:
- Tolera espaços extras e trailing whitespace.
- Categoria é apenas dica visual; o supertipo de cada item vem do
  snapshot (ou re-resolvido via `IRepositorioCartas` quando importando
  carta nunca vista).
- Linha não parseável ⇒ `Result::Erro{linha, mensagem}` apontando
  número de linha 1-based.

## Comportamentos da UI

- **Clique em qualquer carta** (busca, strip, lista textual) abre o
  mesmo `PopoverCarta`. Único caminho de mutação visível.
- **Limite 4×** desabilita o `+` no popover (botão fica disabled e
  mostra `× máx (4/4)`); energia básica é isenta.
- **Auto-save** debounced 500 ms; texto `salvo automaticamente` no
  header.
- **Header do editor**: nome editável inline (`QLineEdit` sem borda),
  contador `60/60 ✓` com cor (verde/amarelo/vermelho), botão Exportar.
- **Hub "Decks"**: cards com nome, status de validade, ações
  `[Abrir] [Duplicar] [Deletar] [Exportar]` + botões `+ Novo` /
  `Importar texto`.
- **Sem botão Reserva** nesta versão.

## Estratégia de testes (TDD)

Tudo via test-first. Quatro níveis, cada um cobrindo uma fronteira clara.

### 1. Domínio puro

`tests/test_validacao_deck.cpp` — valida regras de
`ServicoDeckbuilder`:

- `deckVazio_validar_retornaIncompleto`: 0 cartas → estado incompleto, sem violações.
- `cincoCopiasDeNaoBasica_violaLimiteDe4`: 5× Pikachu → `LimiteAtingido` com `carta_id`.
- `dezCopiasDeEnergiaBasica_naoViolaRegraDe4`: 10× Lightning Energy básica → válido.
- `sessentaCartasExatas_retornaCompletoEValido`: 60 cartas distribuídas → `Completo, Valido`.
- `cinquentaEOitoCartas_retornaIncompleto`: 58/60 → flag `Incompleto(58, 60)`.

### 2. Serializador PTCGL

`tests/test_serializador_ptcgl.cpp`:

- `emitir_deckCompleto_geraFormatoOficialEsperado`: dado um `Deck`
  conhecido, `emitir()` retorna texto byte-for-byte igual ao formato
  oficial.
- `parsear_textoOficial_retornaDeckIdentico`: round-trip — texto
  canônico → `Deck` → `emitir` → mesmo texto.
- `parsear_linhaInvalida_retornaErroComLinhaENumero`: linha
  `4 SEM NUMERO` → `Result::Erro{linha=3, mensagem}`.
- `parsear_quantidadeDeBasicaIlimitada_aceita`:
  `15 Lightning Energy SVE 8` é aceito sem violação.

### 3. Repositório SQLite

`tests/test_repositorio_decks_sqlite.cpp` — usa banco `:memory:`:

- `criar_deck_persisteELista`: criar → `listar()` retorna 1 entrada.
- `atualizar_substituiItens`: `atualizar(deck)` reescreve `deck_cartas`
  transacionalmente.
- `deletar_remove_emCascata`: `deletar(deck_id)` → itens daquele deck
  somem.
- `migrar_idempotente`: chamar `migrar()` 2× não falha nem duplica
  tabelas.

### 4. UI (Qt6::Test + Widgets, com fakes)

`tests/test_aba_deckbuilder.cpp`:

- `popover_clicaAdicionar_chamaServicoTentarAdicionar`: clica `+` → fake
  registra chamada com a carta certa.
- `popover_quantidadeIgualA4_botaoAdicionarFicaDisabled`:
  `quantidade(carta)==4` e não-básica → `+` disabled.
- `headerValidade_renderizaCorPorEstado`: total=60 verde, 58 amarelo,
  65 vermelho.
- `editarNome_disparaAutoSaveDebounce500ms`: typing N vezes →
  `repositorio_fake.atualizar` foi chamado 1× após 500 ms.

### Ordem de implementação

Cada item começa com seu teste RED.

1. `dominio/entidades/deck.h`, `deck_item.h`, `estado_validacao_deck.h`
   (sem teste — structs puros).
2. Interfaces: `IRepositorioDecks`, `IServicoDeckbuilder`,
   `ISerializadorPtcgl`.
3. `ServicoDeckbuilder` (TDD com `test_validacao_deck.cpp`).
4. `SerializadorPtcgl` (TDD com `test_serializador_ptcgl.cpp`).
5. `RepositorioDecksSqlite` (TDD com
   `test_repositorio_decks_sqlite.cpp`, banco `:memory:`).
6. `AbaDecks` (UI hub) com TDD parcial: criação, listagem, ações.
7. `AbaDeckbuilder` + `PopoverCarta` + `StripCartasDeck` +
   `PainelListaDeck` (TDD com `test_aba_deckbuilder.cpp`).
8. Integração final via `JanelaPrincipal` + auto-migration na inicialização.

## Riscos e armadilhas

- **Snapshot vs cache divergem**: snapshot fica preso ao nome/set
  registrados na adição. Se a pokemontcg.io algum dia corrigir um
  número errado, o deck antigo continua mostrando o número antigo. É um
  trade-off aceito — preserva a possibilidade de export offline.
- **Energia básica detectada errado**: confiamos em
  `subtipos.contains("Basic")` da pokemontcg.io. Se algum card vier
  sem o subtype, regra de 4 vai aplicar incorretamente. Mitigação: log
  de warning quando supertipo é "Energy" mas faltam subtypes.
- **PTCGL e mudanças de formato**: o formato oficial pode mudar (novos
  blocos, codificação de promo). Parser é estrito; se mudar, precisa
  atualização. Round-trip test pega quebras durante refactors.
- **Auto-save em deck inválido**: salvar deck com 5× Pikachu é
  permitido — abrindo de novo o estado vermelho persiste. Esperado.
- **Concorrência entre múltiplas abas do mesmo deck**: prevenido — o
  hub bloqueia abrir uma 2ª aba do mesmo `deck.id` (foca a existente).

## Próximos passos

Com o spec aprovado, invoca-se a skill `superpowers:writing-plans` para
gerar o plano de implementação detalhado, item por item, em ordem de
dependência. O plano também é versionado em `docs/superpowers/`.
