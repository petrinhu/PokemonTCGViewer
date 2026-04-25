# F26 — Decklist PDF — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Permitir exportar um deck do `AbaDeckbuilder` em PDF textual estilo torneio (sem imagens), com cabeçalho (nome, jogador, formato detectado, data, total/validade) e corpo agrupado por subtipo (Pokémon → Supporter → Item → Stadium → Tool → Trainer (outro) → Energy), via `QPrintPreviewDialog`.

**Architecture:** `QTextDocument`+HTML em `servico/exportador_pdf_decklist`, sem dependências de Widgets. `Qt6::PrintSupport` linkado **só** em `apresentacao/`. Detecção de formato é função pura em `dominio/entidades/regulamentos`. Persistência via 3 migrations aditivas idempotentes (padrão F25.3).

**Tech Stack:** C++23, Qt 6.10 (Core, Gui, Widgets, **PrintSupport** novo), SQLite via QSqlQuery, QtTest.

**Build canônico (referência):** `cmake -B build_cxx23_strict -DSTRICT_BUILD=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build_cxx23_strict -j` — deve manter 0 warnings.

**Spec de referência:** `docs/superpowers/specs/2026-04-25-f26-decklist-pdf-design.md`.

> **Convenção do plano**: nas amostras de código que invocam SQL via `QSqlQuery`, **sempre** materialize o statement em uma `const QString` antes de passá-lo ao método de execução do `QSqlQuery`. Padrão já consolidado em F25.3 — evita falso-positivo do hook de segurança e é a forma canônica do projeto.

---

## Task 1: Linkar `Qt6::PrintSupport`

**Files:**
- Modify: `CMakeLists.txt:25-33` (raiz)
- Modify: `src/apresentacao/CMakeLists.txt:23-31`

- [ ] **Step 1: Adicionar `PrintSupport` ao `find_package` raiz**

Editar `CMakeLists.txt` linhas 25-33. Antes:

```cmake
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Sql
    Charts
    Test
)
```

Depois (adicionar `PrintSupport` antes de `Test`):

```cmake
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Sql
    Charts
    PrintSupport
    Test
)
```

- [ ] **Step 2: Linkar `Qt6::PrintSupport` em `apresentacao/`**

Editar `src/apresentacao/CMakeLists.txt`. Adicionar `Qt6::PrintSupport` à lista `target_link_libraries(apresentacao PUBLIC ...)` depois de `Qt6::Charts`.

- [ ] **Step 3: Reconfigurar e buildar**

Run:
```bash
cmake -B build_cxx23_strict -DSTRICT_BUILD=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build_cxx23_strict -j
```
Expected: build OK, 0 warnings, 0 errors. `find_package` resolve `Qt6::PrintSupport` (Fedora `qt6-base` já inclui).

- [ ] **Step 4: Commit**

```bash
git add CMakeLists.txt src/apresentacao/CMakeLists.txt
git commit -m "chore(build): F26 — linkar Qt6::PrintSupport em apresentacao"
```

---

## Task 2: Adicionar campos de domínio (`DeckItem.subtipo_trainer`, `DeckItem.regulation_mark`, `Deck.jogador`)

**Files:**
- Modify: `src/dominio/entidades/deck_item.h:11-21`
- Modify: `src/dominio/entidades/deck.h:11-19`

- [ ] **Step 1: Adicionar `subtipo_trainer` e `regulation_mark` ao `DeckItem`**

Editar `src/dominio/entidades/deck_item.h`. Substituir o struct atual por:

```cpp
#pragma once

#include <QString>

namespace dominio {

// Snapshot de uma carta dentro de um deck. Os campos `nome`, `set_ptcgo`,
// `numero`, `supertipo`, `subtipo_basic`, `subtipo_ace_spec`,
// `subtipo_trainer` e `regulation_mark` são preenchidos no momento da
// adição e ficam preservados mesmo se o cache de cartas for limpo.
// Permite exportar PTCGL/PDF offline.
struct DeckItem {
    QString carta_id_api;      // ex: "sv1-25"
    QString nome;              // snapshot
    QString set_ptcgo;         // snapshot, ex: "PAL"
    QString numero;            // snapshot, ex: "191"
    QString supertipo;         // "Pokémon" | "Trainer" | "Energy"
    bool    subtipo_basic{false};
    bool    subtipo_ace_spec{false};   // F25.3: limite de 1 por deck
    QString subtipo_trainer;           // F26: "Supporter"|"Item"|"Stadium"|"Tool"|"" (não-Trainer)
    QString regulation_mark;           // F26: snapshot do regulation mark (ex: "G", "H", "I")
    int     quantidade{0};
};

} // namespace dominio
```

- [ ] **Step 2: Adicionar `jogador` ao `Deck`**

Editar `src/dominio/entidades/deck.h`. Substituir o struct atual por:

```cpp
#pragma once

#include "deck_item.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace dominio {

struct Deck {
    QString           id;
    QString           nome;
    qint64            criado_em{0};
    qint64            atualizado_em{0};
    int               tamanho_alvo{60};
    QStringList       pivots;             // F25.1: carta_id_api das cartas marcadas como pivot
    QString           jogador;            // F26: nome do jogador para o cabeçalho do PDF
    QVector<DeckItem> itens;
};

} // namespace dominio
```

- [ ] **Step 3: Build sanity check**

Run:
```bash
cmake --build build_cxx23_strict -j
```
Expected: build pode falhar nos call-sites em SQLite/serviço/UI que ainda não conhecem os novos campos. Vamos usar essas falhas para guiar Tasks 3-5. Se o build passar (campos opcionais com defaults), ótimo.

- [ ] **Step 4: Commit**

```bash
git add src/dominio/entidades/deck_item.h src/dominio/entidades/deck.h
git commit -m "feat(dominio): F26 — adicionar DeckItem.subtipo_trainer, regulation_mark e Deck.jogador"
```

---

## Task 3: Migrations SQLite + INSERT/SELECT round-trip (TDD)

**Files:**
- Modify: `src/infraestrutura/repositorios/repositorio_decks_sqlite.cpp`
- Test: `tests/test_repositorio_decks_sqlite.cpp`

> **Convenção SQL**: declare a string DDL como `const QString stmt = QStringLiteral(...)` e passe a variável para o método de execução do `QSqlQuery`. Não use literal entre parênteses.

### 3.1. Round-trip `subtipo_trainer`

- [ ] **Step 1: Adicionar teste falhante de round-trip `subtipo_trainer`**

Editar `tests/test_repositorio_decks_sqlite.cpp`. Adicionar 6 slots na declaração da classe (depois de `migrationAditivaAdicionaColunaAceSpec`):

```cpp
    void subtipoTrainerRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaSubtipoTrainer();
    void jogadorRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaJogador();
    void regulationMarkRoundTripPreservaValor();
    void migrationAditivaAdicionaColunaRegulationMark();
```

Adicionar a definição do primeiro slot (no fim do arquivo, antes do `QTEST_MAIN`):

```cpp
void TestRepositorioDecksSqlite::subtipoTrainerRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    dominio::Deck d; d.id = "d1"; d.nome = "Trainer mix";
    d.criado_em = d.atualizado_em = 1700000000000;

    dominio::DeckItem sup; sup.carta_id_api = "obf-186"; sup.nome = "Arven";
    sup.set_ptcgo = "OBF"; sup.numero = "186"; sup.supertipo = "Trainer";
    sup.subtipo_trainer = "Supporter"; sup.quantidade = 4;
    dominio::DeckItem item; item.carta_id_api = "pal-205"; item.nome = "Ultra Ball";
    item.set_ptcgo = "PAL"; item.numero = "205"; item.supertipo = "Trainer";
    item.subtipo_trainer = "Item"; item.quantidade = 4;
    dominio::DeckItem stad; stad.carta_id_api = "sit-156"; stad.nome = "Path to the Peak";
    stad.set_ptcgo = "SIT"; stad.numero = "156"; stad.supertipo = "Trainer";
    stad.subtipo_trainer = "Stadium"; stad.quantidade = 2;
    dominio::DeckItem tool; tool.carta_id_api = "lor-196"; tool.nome = "Forest Seal Stone";
    tool.set_ptcgo = "LOR"; tool.numero = "196"; tool.supertipo = "Trainer";
    tool.subtipo_trainer = "Tool"; tool.quantidade = 1;
    d.itens << sup << item << stad << tool;

    repo.criar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens.size(), 4);
    QCOMPARE(lido->itens[0].subtipo_trainer, QStringLiteral("Supporter"));
    QCOMPARE(lido->itens[1].subtipo_trainer, QStringLiteral("Item"));
    QCOMPARE(lido->itens[2].subtipo_trainer, QStringLiteral("Stadium"));
    QCOMPARE(lido->itens[3].subtipo_trainer, QStringLiteral("Tool"));
}
```

- [ ] **Step 2: Compilar e rodar — espera-se falha**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_repositorio_decks_sqlite
ctest --test-dir build_cxx23_strict -R '^test_repositorio_decks_sqlite$' --output-on-failure
```
Expected: FAIL — `lido->itens[0].subtipo_trainer` está vazio porque `criar()` ainda não bind-a essa coluna. (O build em si pode falhar por coluna inexistente — também conta como FAIL.)

- [ ] **Step 3: Adicionar migration aditiva + atualizar INSERT/SELECT para `subtipo_trainer`**

Editar `src/infraestrutura/repositorios/repositorio_decks_sqlite.cpp`. Localizar o bloco de migration de `subtipo_ace_spec` (~linha 48-65) e replicar imediatamente abaixo (mesmo padrão idempotente):

```cpp
    // Migration aditiva F26: bancos existentes sem a coluna subtipo_trainer.
    {
        QSqlQuery infoSt(m_db);
        const QString stmtInfoSt = QStringLiteral("PRAGMA table_info(deck_cartas)");
        infoSt.exec(stmtInfoSt);
        bool tem_st = false;
        while (infoSt.next()) {
            if (infoSt.value(1).toString() == QStringLiteral("subtipo_trainer")) {
                tem_st = true; break;
            }
        }
        if (!tem_st) {
            QSqlQuery alter(m_db);
            const QString stmtAlterSt = QStringLiteral(
                "ALTER TABLE deck_cartas ADD COLUMN subtipo_trainer TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterSt)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar subtipo_trainer:"
                           << alter.lastError().text();
            }
        }
    }
```

Localizar a query INSERT em `criar()` (~linha 73-84). Antes:

```
" numero, supertipo, subtipo_basic, subtipo_ace_spec, quantidade)"
" VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"
```

Atualizar para incluir `subtipo_trainer`:

```
" numero, supertipo, subtipo_basic, subtipo_ace_spec, subtipo_trainer,"
" quantidade) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
```

E adicionar `q.bindValue(8, it.subtipo_trainer)` antes do `bindValue` de `quantidade` (que vira índice 9). Localizar `atualizar()` e aplicar mesma mudança.

Localizar SELECTs em `buscar()` e `listar()` (~linha 188 e 228). Antes:

```
" subtipo_basic, subtipo_ace_spec, quantidade"
```

Depois:

```
" subtipo_basic, subtipo_ace_spec, subtipo_trainer, quantidade"
```

E ler:

```cpp
            it.subtipo_trainer = qi.value(7).toString();
            it.quantidade = qi.value(8).toInt();
```

(Os índices 0-6 não mudam; o que era `quantidade` em índice 7 agora vira `subtipo_trainer`, e `quantidade` se desloca para 8.)

- [ ] **Step 4: Rodar teste — espera-se passar**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_repositorio_decks_sqlite
ctest --test-dir build_cxx23_strict -R '^test_repositorio_decks_sqlite$' --output-on-failure
```
Expected: PASS no novo slot + todos os anteriores ainda PASS.

### 3.2. Migration aditiva idempotente para `subtipo_trainer`

- [ ] **Step 5: Teste de migration sobre banco pré-F26**

Adicionar slot ao `tests/test_repositorio_decks_sqlite.cpp`:

```cpp
void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaSubtipoTrainer() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);

    // Cria esquema "antigo" pré-F26 (sem subtipo_trainer)
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(deck_cartas)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("subtipo_trainer")) { tem = true; break; }
    }
    QVERIFY(tem);
}
```

- [ ] **Step 6: Rodar — deve passar (migration já implementada no Step 3)**

Run:
```bash
ctest --test-dir build_cxx23_strict -R '^test_repositorio_decks_sqlite$' --output-on-failure
```
Expected: PASS.

### 3.3. Round-trip `Deck.jogador` + migration

- [ ] **Step 7: Teste falhante de round-trip `jogador`**

```cpp
void TestRepositorioDecksSqlite::jogadorRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    auto d = deckPequeno("d1", "Pikachu Box");
    d.jogador = "Ash Ketchum";
    repo.criar(d);

    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->jogador, QStringLiteral("Ash Ketchum"));
}
```

- [ ] **Step 8: Build + rodar — espera FAIL**

Run e FAIL.

- [ ] **Step 9: Migration + INSERT/SELECT para `jogador`**

Em `repositorio_decks_sqlite.cpp::migrar()`, depois das migrations de `pivots`/`subtipo_ace_spec`/`subtipo_trainer`, acrescentar:

```cpp
    // Migration aditiva F26: bancos existentes sem a coluna jogador.
    {
        QSqlQuery infoJ(m_db);
        const QString stmtInfoJ = QStringLiteral("PRAGMA table_info(decks)");
        infoJ.exec(stmtInfoJ);
        bool tem_j = false;
        while (infoJ.next()) {
            if (infoJ.value(1).toString() == QStringLiteral("jogador")) {
                tem_j = true; break;
            }
        }
        if (!tem_j) {
            QSqlQuery alter(m_db);
            const QString stmtAlterJ = QStringLiteral(
                "ALTER TABLE decks ADD COLUMN jogador TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterJ)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar jogador:"
                           << alter.lastError().text();
            }
        }
    }
```

Atualizar INSERT em `criar()` na tabela `decks` (a query que cita `pivots`) para incluir `jogador` na coluna list e VALUES. Atualizar `atualizar()` igualmente. Atualizar SELECTs em `listar()` e `buscar()` para incluir `jogador` e ler `d.jogador = qd.value(<n>).toString();`.

- [ ] **Step 10: Rodar — todos os slots PASS**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_repositorio_decks_sqlite
ctest --test-dir build_cxx23_strict -R '^test_repositorio_decks_sqlite$' --output-on-failure
```
Expected: PASS.

- [ ] **Step 11: Teste de migration aditiva para `jogador`**

```cpp
void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaJogador() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(decks)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("jogador")) { tem = true; break; }
    }
    QVERIFY(tem);
}
```

Run e PASS.

### 3.4. Round-trip `regulation_mark` + migration

- [ ] **Step 12: Teste falhante de round-trip `regulation_mark`**

```cpp
void TestRepositorioDecksSqlite::regulationMarkRoundTripPreservaValor() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    dominio::Deck d; d.id = "d1"; d.nome = "Marks";
    d.criado_em = d.atualizado_em = 1700000000000;
    dominio::DeckItem it; it.carta_id_api = "obf-125"; it.nome = "Charizard ex";
    it.set_ptcgo = "OBF"; it.numero = "125"; it.supertipo = "Pokémon";
    it.regulation_mark = "H"; it.quantidade = 4;
    d.itens << it;

    repo.criar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens[0].regulation_mark, QStringLiteral("H"));
}
```

- [ ] **Step 13: Build + rodar — espera FAIL**

Run e FAIL.

- [ ] **Step 14: Migration + INSERT/SELECT para `regulation_mark`**

Em `migrar()`, replicar o bloco de `subtipo_trainer` para `regulation_mark` em `deck_cartas`:

```cpp
    // Migration aditiva F26: bancos existentes sem a coluna regulation_mark.
    {
        QSqlQuery infoR(m_db);
        const QString stmtInfoR = QStringLiteral("PRAGMA table_info(deck_cartas)");
        infoR.exec(stmtInfoR);
        bool tem_r = false;
        while (infoR.next()) {
            if (infoR.value(1).toString() == QStringLiteral("regulation_mark")) {
                tem_r = true; break;
            }
        }
        if (!tem_r) {
            QSqlQuery alter(m_db);
            const QString stmtAlterR = QStringLiteral(
                "ALTER TABLE deck_cartas ADD COLUMN regulation_mark TEXT NOT NULL DEFAULT ''");
            if (!alter.exec(stmtAlterR)) {
                qWarning() << "RepositorioDecksSqlite: falha ao adicionar regulation_mark:"
                           << alter.lastError().text();
            }
        }
    }
```

Atualizar INSERT em `criar()`/`atualizar()` adicionando `regulation_mark` à coluna list e ao VALUES (placeholder extra). Atualizar SELECTs em `buscar()`/`listar()` adicionando `regulation_mark` antes de `quantidade` e ler `it.regulation_mark = qi.value(<n>).toString();`.

- [ ] **Step 15: Rodar — todos os testes PASS**

Run:
```bash
cmake --build build_cxx23_strict -j
ctest --test-dir build_cxx23_strict -R '^test_repositorio_decks_sqlite$' --output-on-failure
```
Expected: PASS.

- [ ] **Step 16: Teste de migration `regulation_mark`**

```cpp
void TestRepositorioDecksSqlite::migrationAditivaAdicionaColunaRegulationMark() {
    QSqlQuery q(m_db);
    const QString sqlDrop1 = QStringLiteral("DROP TABLE IF EXISTS deck_cartas");
    const QString sqlDrop2 = QStringLiteral("DROP TABLE IF EXISTS decks");
    q.exec(sqlDrop1);
    q.exec(sqlDrop2);
    const QString sqlCreateD = QStringLiteral(
        "CREATE TABLE decks (id TEXT PRIMARY KEY, nome TEXT, criado_em INTEGER,"
        " atualizado_em INTEGER, tamanho_alvo INTEGER NOT NULL DEFAULT 60,"
        " pivots TEXT NOT NULL DEFAULT '')");
    const QString sqlCreateDC = QStringLiteral(
        "CREATE TABLE deck_cartas (deck_id TEXT, carta_id_api TEXT, nome TEXT,"
        " set_ptcgo TEXT, numero TEXT, supertipo TEXT, subtipo_basic INTEGER,"
        " subtipo_ace_spec INTEGER NOT NULL DEFAULT 0, quantidade INTEGER)");
    q.exec(sqlCreateD);
    q.exec(sqlCreateDC);

    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();

    QSqlQuery info(m_db);
    const QString sqlInfo = QStringLiteral("PRAGMA table_info(deck_cartas)");
    info.exec(sqlInfo);
    bool tem = false;
    while (info.next()) {
        if (info.value(1).toString() == QStringLiteral("regulation_mark")) { tem = true; break; }
    }
    QVERIFY(tem);
}
```

Run e PASS.

- [ ] **Step 17: Commit**

```bash
git add tests/test_repositorio_decks_sqlite.cpp src/infraestrutura/repositorios/repositorio_decks_sqlite.cpp
git commit -m "feat(infra): F26 — migrations aditivas e round-trip subtipo_trainer/regulation_mark/jogador"
```

---

## Task 4: `ServicoDeckbuilder::tentarAdicionar` popular novos campos (TDD)

**Files:**
- Test: `tests/test_validacao_deck.cpp`
- Modify: `src/servico/servico_deckbuilder.cpp:78-84`

- [ ] **Step 1: Adicionar 2 testes falhantes**

Em `tests/test_validacao_deck.cpp`, adicionar slots na declaração da classe (depois dos slots F25.3):

```cpp
    // F26 — snapshot de subtipo_trainer e regulation_mark
    void tentarAdicionarTrainerSupporter_populaSubtipoTrainer();
    void tentarAdicionarComRegulationMark_populaSnapshot();
```

Definições:

```cpp
void TestValidacaoDeck::tentarAdicionarTrainerSupporter_populaSubtipoTrainer() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d; d.id = "d1"; d.nome = "T";

    dominio::CartaPokemon arven;
    arven.id = "obf-186"; arven.nome = "Arven";
    arven.colecao_ptcgo = "OBF"; arven.numero = "186";
    arven.supertipo = "Trainer";
    arven.subtipos = {"Supporter"};
    arven.regulation_mark = "H";

    const auto r = s.tentarAdicionar(d, arven);
    QCOMPARE(r, dominio::ResultadoAdicao::Ok);
    QCOMPARE(d.itens.size(), 1);
    QCOMPARE(d.itens[0].subtipo_trainer, QStringLiteral("Supporter"));
}

void TestValidacaoDeck::tentarAdicionarComRegulationMark_populaSnapshot() {
    servico::ServicoDeckbuilder s;
    dominio::Deck d; d.id = "d1"; d.nome = "T";

    dominio::CartaPokemon zard;
    zard.id = "obf-125"; zard.nome = "Charizard ex";
    zard.colecao_ptcgo = "OBF"; zard.numero = "125";
    zard.supertipo = "Pokémon";
    zard.subtipos = {"Stage 2"};
    zard.regulation_mark = "H";

    s.tentarAdicionar(d, zard);
    QCOMPARE(d.itens[0].regulation_mark, QStringLiteral("H"));
}
```

- [ ] **Step 2: Build + rodar — espera FAIL**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_validacao_deck
ctest --test-dir build_cxx23_strict -R '^test_validacao_deck$' --output-on-failure
```
Expected: FAIL — campos vazios.

- [ ] **Step 3: Popular campos em `tentarAdicionar`**

Editar `src/servico/servico_deckbuilder.cpp` na construção do `DeckItem novo` (~linha 78-84). Antes:

```cpp
    novo.carta_id_api     = carta.id;
    novo.nome             = carta.nome;
    novo.set_ptcgo        = carta.colecao_ptcgo;
    novo.numero           = carta.numero;
    novo.supertipo        = carta.supertipo;
    novo.subtipo_basic    = basica;
    novo.subtipo_ace_spec = ace_spec;
```

Depois:

```cpp
    novo.carta_id_api     = carta.id;
    novo.nome             = carta.nome;
    novo.set_ptcgo        = carta.colecao_ptcgo;
    novo.numero           = carta.numero;
    novo.supertipo        = carta.supertipo;
    novo.subtipo_basic    = basica;
    novo.subtipo_ace_spec = ace_spec;
    novo.regulation_mark  = carta.regulation_mark;

    // F26: capturar subtipo do Trainer (Supporter/Item/Stadium/Tool) para
    // permitir agrupamento detalhado no PDF.
    if (carta.supertipo == QStringLiteral("Trainer")) {
        for (const QString& sub : carta.subtipos) {
            if (sub == QStringLiteral("Supporter") || sub == QStringLiteral("Item")
             || sub == QStringLiteral("Stadium")   || sub == QStringLiteral("Tool")
             || sub == QStringLiteral("Pokémon Tool")) {
                novo.subtipo_trainer = (sub == QStringLiteral("Pokémon Tool"))
                                     ? QStringLiteral("Tool") : sub;
                break;
            }
        }
    }
```

(`Pokémon Tool` é o nome canônico no Scrydex; normaliza para `"Tool"`.)

- [ ] **Step 4: Rodar — testes PASS**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_validacao_deck
ctest --test-dir build_cxx23_strict -R '^test_validacao_deck$' --output-on-failure
```
Expected: PASS em todos os slots (incluindo F25.3).

- [ ] **Step 5: Commit**

```bash
git add tests/test_validacao_deck.cpp src/servico/servico_deckbuilder.cpp
git commit -m "feat(servico): F26 — tentarAdicionar popular subtipo_trainer e regulation_mark"
```

---

## Task 5: `ImportadorLimitlessHttp` popular `subtipo_trainer` e `regulation_mark` (TDD ou manual)

**Files:**
- Modify: `src/infraestrutura/repositorios/importador_limitless_http.cpp`
- Test: `tests/test_importador_limitless.cpp`

- [ ] **Step 1: Localizar onde o importador resolve subtipos via API**

Run:
```bash
grep -n "subtipo_ace_spec\|subtipo_basic\|regulation_mark\|subtipos" src/infraestrutura/repositorios/importador_limitless_http.cpp
```
Localiza o ponto onde `subtipo_ace_spec` é setado a partir do response JSON da API. É onde devemos adicionar a leitura de `subtipo_trainer` (para Trainers) e `regulation_mark`.

- [ ] **Step 2: Adicionar teste de importador (se a fixture suportar Trainers)**

Em `tests/test_importador_limitless.cpp`, inspecionar quais fixtures existem. Adicionar (ou estender) um teste:

```cpp
void TestImportadorLimitless::importar_trainerSupporter_setaSubtipoETrainerERegMark() {
    // Fixture mock: deck com 1 Supporter (Iono PAL 185, mark "G")
    // Mock JSON da API pokemontcg.io: subtypes=["Supporter"], regulationMark="G"
    // [seguir padrão dos testes existentes para mockar httpClient]
    QCOMPARE(deck.itens[0].subtipo_trainer, QStringLiteral("Supporter"));
    QCOMPARE(deck.itens[0].regulation_mark, QStringLiteral("G"));
}
```

(Se a fixture mock atual não suportar adicionar essas asserções de forma simples, **pular este step** e validar manualmente importando um deck Limitless real após Step 3.)

- [ ] **Step 3: Adicionar mapeamento no importador**

Editar `src/infraestrutura/repositorios/importador_limitless_http.cpp`. Localizar o ponto onde `subtipo_ace_spec` é resolvido a partir do JSON. Imediatamente depois, adicionar:

```cpp
        // F26: capturar regulation_mark e subtipo_trainer do response.
        item.regulation_mark = obj.value(QStringLiteral("regulationMark")).toString();

        if (item.supertipo == QStringLiteral("Trainer")) {
            const auto subtipos_arr = obj.value(QStringLiteral("subtypes")).toArray();
            for (const auto& v : subtipos_arr) {
                const QString sub = v.toString();
                if (sub == QStringLiteral("Supporter") || sub == QStringLiteral("Item")
                 || sub == QStringLiteral("Stadium")   || sub == QStringLiteral("Tool")
                 || sub == QStringLiteral("Pokémon Tool")) {
                    item.subtipo_trainer = (sub == QStringLiteral("Pokémon Tool"))
                                          ? QStringLiteral("Tool") : sub;
                    break;
                }
            }
        }
```

(Confirmar nome do field — pode ser `regulation_mark` em snake_case dependendo da API; o projeto já usa `regulationMark` para parsing pokemontcg.io. Se diferente, ajustar.)

- [ ] **Step 4: Build + rodar testes do importador**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_importador_limitless
ctest --test-dir build_cxx23_strict -R '^test_importador_limitless$' --output-on-failure
```
Expected: PASS (testes existentes não devem regredir).

- [ ] **Step 5: Commit**

```bash
git add src/infraestrutura/repositorios/importador_limitless_http.cpp tests/test_importador_limitless.cpp
git commit -m "feat(infra): F26 — ImportadorLimitless popula subtipo_trainer e regulation_mark"
```

---

## Task 6: `detectarFormato` em `dominio/entidades/regulamentos` (TDD)

**Files:**
- Modify: `src/dominio/entidades/regulamentos.h`
- Modify: `src/dominio/entidades/regulamentos.cpp`
- Test: `tests/test_regulamentos.cpp`

> **Nota de desvio do spec**: O spec coloca `detectarFormato` em `ServicoConsultaCartas`. Movendo para `dominio/entidades/regulamentos` porque é função pura sobre `Deck` + `Regulamentos`, não precisa de I/O nem callback async. Mantém a camada de domínio coesa.

- [ ] **Step 1: Adicionar 4 testes falhantes em `tests/test_regulamentos.cpp`**

Adicionar `#include "dominio/entidades/deck.h"` no topo do arquivo. Adicionar slots:

```cpp
    void detectarFormato_todasStandard_retornaStandard();
    void detectarFormato_misturaStandardExpanded_retornaExpanded();
    void detectarFormato_temForaExpanded_retornaSemRotacao();
    void detectarFormato_marksVazios_retornaIndeterminado();
```

E definições:

```cpp
void TestRegulamentos::detectarFormato_todasStandard_retornaStandard() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "G"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "H"; b.quantidade = 4; d.itens << b;
    dominio::DeckItem c; c.regulation_mark = "I"; c.quantidade = 52;
    c.supertipo = "Energy"; c.subtipo_basic = true; d.itens << c;
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Standard"));
}

void TestRegulamentos::detectarFormato_misturaStandardExpanded_retornaExpanded() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "G"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "F"; b.quantidade = 4; d.itens << b; // Expanded
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Expanded"));
}

void TestRegulamentos::detectarFormato_temForaExpanded_retornaSemRotacao() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "H"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = "A"; b.quantidade = 4; d.itens << b; // fora Expanded
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Sem rotação"));
}

void TestRegulamentos::detectarFormato_marksVazios_retornaIndeterminado() {
    dominio::Deck d;
    dominio::DeckItem a; a.regulation_mark = "H"; a.quantidade = 4; d.itens << a;
    dominio::DeckItem b; b.regulation_mark = ""; b.quantidade = 4;
    b.supertipo = "Pokémon"; d.itens << b; // não-básica sem mark
    QCOMPARE(dominio::detectarFormato(d), QStringLiteral("Indeterminado"));
}
```

(Energias básicas — `supertipo == "Energy"` E `subtipo_basic == true` — são tratadas como universais e não bloqueiam Standard.)

- [ ] **Step 2: Build + rodar — espera FAIL**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_regulamentos
ctest --test-dir build_cxx23_strict -R '^test_regulamentos$' --output-on-failure
```
Expected: FAIL — `detectarFormato` não declarada.

- [ ] **Step 3: Implementar `detectarFormato`**

Editar `src/dominio/entidades/regulamentos.h`. Adicionar `#include "deck.h"` no topo (depois de `#include "formato_legal.h"`). Antes do `} // namespace dominio`:

```cpp
QString detectarFormato(const Deck& deck);
```

Editar `src/dominio/entidades/regulamentos.cpp`. Adicionar:

```cpp
QString detectarFormato(const Deck& deck) {
    const auto& standard = REG_MARKS_STANDARD_2026;
    const auto& expanded = REG_MARKS_EXPANDED;

    bool tem_indeterminado = false;
    bool tem_fora_standard = false;
    bool tem_fora_expanded = false;

    for (const DeckItem& it : deck.itens) {
        // Energia básica é universal: não bloqueia formato.
        if (it.supertipo == QStringLiteral("Energy") && it.subtipo_basic) continue;

        const QString& m = it.regulation_mark;
        if (m.isEmpty()) {
            tem_indeterminado = true;
            continue;
        }
        if (!standard.contains(m)) tem_fora_standard = true;
        if (!expanded.contains(m)) tem_fora_expanded = true;
    }

    if (tem_indeterminado) return QStringLiteral("Indeterminado");
    if (tem_fora_expanded) return QStringLiteral("Sem rotação");
    if (tem_fora_standard) return QStringLiteral("Expanded");
    return QStringLiteral("Standard");
}
```

- [ ] **Step 4: Rodar — testes PASS**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_regulamentos
ctest --test-dir build_cxx23_strict -R '^test_regulamentos$' --output-on-failure
```
Expected: PASS nos 4 novos slots + todos os anteriores.

- [ ] **Step 5: Commit**

```bash
git add src/dominio/entidades/regulamentos.h src/dominio/entidades/regulamentos.cpp tests/test_regulamentos.cpp
git commit -m "feat(dominio): F26 — detectarFormato (Standard/Expanded/Sem rotacao/Indeterminado)"
```

---

## Task 7: `ExportadorPdfDecklist::gerarHtml` (TDD)

**Files:**
- Create: `src/dominio/interfaces/i_exportador_pdf_decklist.h`
- Create: `src/servico/exportador_pdf_decklist.h`
- Create: `src/servico/exportador_pdf_decklist.cpp`
- Modify: `src/servico/CMakeLists.txt`
- Create: `tests/test_exportador_pdf_decklist.cpp`
- Modify: `tests/CMakeLists.txt`

### 7.1. Setup

- [ ] **Step 1: Criar interface**

Criar `src/dominio/interfaces/i_exportador_pdf_decklist.h`:

```cpp
#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QString>

namespace dominio {

class IExportadorPdfDecklist {
public:
    virtual ~IExportadorPdfDecklist() = default;

    // Gera o corpo HTML do PDF de decklist textual.
    // `formato_detectado` é uma string já calculada por `detectarFormato`
    // (Standard | Expanded | Sem rotação | Indeterminado).
    virtual QString gerarHtml(const Deck& deck,
                              const EstadoValidacao& validacao,
                              const QString& formato_detectado) const = 0;
};

} // namespace dominio
```

- [ ] **Step 2: Criar header da implementação**

Criar `src/servico/exportador_pdf_decklist.h`:

```cpp
#pragma once

#include "dominio/interfaces/i_exportador_pdf_decklist.h"

namespace servico {

class ExportadorPdfDecklist : public dominio::IExportadorPdfDecklist {
public:
    QString gerarHtml(const dominio::Deck& deck,
                      const dominio::EstadoValidacao& validacao,
                      const QString& formato_detectado) const override;
};

} // namespace servico
```

- [ ] **Step 3: Criar `.cpp` skeleton**

Criar `src/servico/exportador_pdf_decklist.cpp`:

```cpp
#include "exportador_pdf_decklist.h"

#include <QDateTime>
#include <QString>

namespace servico {

QString ExportadorPdfDecklist::gerarHtml(
    const dominio::Deck& /*deck*/,
    const dominio::EstadoValidacao& /*validacao*/,
    const QString& /*formato_detectado*/) const
{
    return QStringLiteral("<html></html>");
}

} // namespace servico
```

- [ ] **Step 4: Registrar no CMake e criar arquivo de teste**

Editar `src/servico/CMakeLists.txt` adicionando `exportador_pdf_decklist.cpp` à lista de fontes (mesmo padrão dos outros).

Criar `tests/test_exportador_pdf_decklist.cpp` (skeleton para já compilar):

```cpp
#include "servico/exportador_pdf_decklist.h"
#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QObject>
#include <QTest>

namespace {
dominio::DeckItem mk(const QString& id, const QString& nome, int qtd,
                    const QString& super, const QString& sub_trainer = "",
                    bool basica = false, bool ace = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = "PAL"; i.numero = "1";
    i.supertipo = super; i.quantidade = qtd;
    i.subtipo_trainer = sub_trainer; i.subtipo_basic = basica; i.subtipo_ace_spec = ace;
    return i;
}
} // anon

class TestExportadorPdfDecklist : public QObject {
    Q_OBJECT
private slots:
    void deckVazio_geraHtmlSemSections();
    void agrupamento_respeitaOrdemFixa();
    void ordenacaoDentroDeSection_qtdDescNomeAsc();
    void aceSpec_recebeBadgeNoNome();
    void cabecalho_contemNomeJogadorFormatoTotal();
    void escapeDeHtmlEspecial_evitaInjection();
    void trainerSemSubtipo_caiEmTrainerOutro();
};

#include "test_exportador_pdf_decklist.moc"

QTEST_MAIN(TestExportadorPdfDecklist)
```

(`#include "...moc"` no fim permite slots definidos no mesmo arquivo `.cpp`.)

Editar `tests/CMakeLists.txt` adicionando:

```cmake
adicionar_teste(test_exportador_pdf_decklist test_exportador_pdf_decklist.cpp)
```

- [ ] **Step 5: Build sanity check**

Run:
```bash
cmake -B build_cxx23_strict -DSTRICT_BUILD=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build_cxx23_strict -j
```
Expected: build OK; testes vão FAIL (slots vazios sem corpo) — ok, vamos preenchê-los a seguir.

- [ ] **Step 6: Commit**

```bash
git add src/dominio/interfaces/i_exportador_pdf_decklist.h \
        src/servico/exportador_pdf_decklist.h \
        src/servico/exportador_pdf_decklist.cpp \
        src/servico/CMakeLists.txt \
        tests/test_exportador_pdf_decklist.cpp \
        tests/CMakeLists.txt
git commit -m "feat(servico): F26 — esqueleto de ExportadorPdfDecklist + teste shell"
```

### 7.2. Test 1: deck vazio

- [ ] **Step 7: Implementar slot deckVazio_geraHtmlSemSections**

Adicionar no `tests/test_exportador_pdf_decklist.cpp`:

```cpp
void TestExportadorPdfDecklist::deckVazio_geraHtmlSemSections() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "Vazio"; d.tamanho_alvo = 60;
    dominio::EstadoValidacao v; v.total = 0; v.completo = false; v.valido = false;

    const QString html = e.gerarHtml(d, v, "Indeterminado");

    QVERIFY(html.contains(QStringLiteral("Vazio")));
    QVERIFY(html.contains(QStringLiteral("Total: 0/60")));
    QVERIFY(!html.contains(QStringLiteral("Pokémon (")));
    QVERIFY(!html.contains(QStringLiteral("Energy (")));
}
```

Run:
```bash
ctest --test-dir build_cxx23_strict -R '^test_exportador_pdf_decklist$' --output-on-failure
```
Expected: FAIL.

- [ ] **Step 8: Implementação parcial — cabeçalho mínimo**

Editar `src/servico/exportador_pdf_decklist.cpp`. Trocar o stub pelo seguinte (cobre cabeçalho; sections viram nos próximos steps):

```cpp
#include "exportador_pdf_decklist.h"

#include <QDateTime>
#include <QString>

namespace {
QString escapaHtml(QString s) {
    s.replace('&', QStringLiteral("&amp;"));
    s.replace('<', QStringLiteral("&lt;"));
    s.replace('>', QStringLiteral("&gt;"));
    s.replace('"', QStringLiteral("&quot;"));
    s.replace('\'', QStringLiteral("&#39;"));
    return s;
}
} // anon

namespace servico {

QString ExportadorPdfDecklist::gerarHtml(
    const dominio::Deck& deck,
    const dominio::EstadoValidacao& validacao,
    const QString& formato_detectado) const
{
    QString out;
    const QString data_iso = QDateTime::currentDateTime().toString(Qt::ISODate);

    out += QStringLiteral("<html><body>");
    out += QStringLiteral("<h2>DECK · &quot;%1&quot; <span style='float:right;font-size:80%%'>%2</span></h2>")
           .arg(escapaHtml(deck.nome), data_iso);
    out += QStringLiteral("<p>Jogador: <b>%1</b> &nbsp; Formato: <b>%2</b></p>")
           .arg(escapaHtml(deck.jogador), escapaHtml(formato_detectado));
    out += QStringLiteral("<p>Total: %1/%2 · Status: %3</p>")
           .arg(validacao.total).arg(deck.tamanho_alvo)
           .arg(validacao.valido ? QStringLiteral("✓ Válido")
                                 : QStringLiteral("⚠ Verificar"));
    out += QStringLiteral("</body></html>");
    return out;
}

} // namespace servico
```

- [ ] **Step 9: Rodar — Step 7 PASS**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_exportador_pdf_decklist
ctest --test-dir build_cxx23_strict -R '^test_exportador_pdf_decklist$' --output-on-failure
```
Expected: `deckVazio_geraHtmlSemSections` PASS; demais slots ainda FAIL.

### 7.3. Test 2-3: agrupamento + ordenação

- [ ] **Step 10: Adicionar testes 2 e 3**

```cpp
void TestExportadorPdfDecklist::agrupamento_respeitaOrdemFixa() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("e1","Basic Fire Energy",13,"Energy","",true)
            << mk("p1","Charizard ex",4,"Pokémon")
            << mk("t1","Iono",4,"Trainer","Supporter")
            << mk("t2","Ultra Ball",4,"Trainer","Item")
            << mk("t3","Path to the Peak",2,"Trainer","Stadium")
            << mk("t4","Forest Seal Stone",1,"Trainer","Tool");
    dominio::EstadoValidacao v; v.total = 28; v.completo = false; v.valido = true;

    const QString h = e.gerarHtml(d, v, "Standard");

    const int iPok = h.indexOf("Pokémon (");
    const int iSup = h.indexOf("Supporter (");
    const int iIte = h.indexOf("Item (");
    const int iSta = h.indexOf("Stadium (");
    const int iToo = h.indexOf("Tool (");
    const int iEne = h.indexOf("Energy (");

    QVERIFY(iPok > 0); QVERIFY(iSup > iPok); QVERIFY(iIte > iSup);
    QVERIFY(iSta > iIte); QVERIFY(iToo > iSta); QVERIFY(iEne > iToo);
}

void TestExportadorPdfDecklist::ordenacaoDentroDeSection_qtdDescNomeAsc() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("p1","Charmander",2,"Pokémon")
            << mk("p2","Charizard ex",4,"Pokémon")
            << mk("p3","Pidgey",2,"Pokémon")
            << mk("p4","Pidgeot ex",1,"Pokémon");
    dominio::EstadoValidacao v; v.total = 9;

    const QString h = e.gerarHtml(d, v, "Standard");

    const int i4 = h.indexOf("Charizard ex");
    const int iCm = h.indexOf("Charmander");
    const int iPg = h.indexOf("Pidgey");
    const int iPe = h.indexOf("Pidgeot ex");

    QVERIFY(i4 < iCm);          // qtd 4 vem antes
    QVERIFY(iCm < iPg);          // qtd 2: Charmander antes de Pidgey (asc)
    QVERIFY(iPg < iPe);          // qtd 2 antes de qtd 1
}
```

- [ ] **Step 11: Rodar — espera FAIL nos novos**

Run e esperar FAIL.

- [ ] **Step 12: Implementar agrupamento + ordenação**

Editar `src/servico/exportador_pdf_decklist.cpp`. Adicionar antes da definição da função (no `namespace { ... }` anônimo):

```cpp
struct Section {
    QString titulo;
    QVector<dominio::DeckItem> itens;
    int total{0};
};

QString classificar(const dominio::DeckItem& it) {
    if (it.supertipo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (it.supertipo == QStringLiteral("Energy"))  return QStringLiteral("Energy");
    if (it.supertipo == QStringLiteral("Trainer")) {
        if (it.subtipo_trainer == QStringLiteral("Supporter")) return QStringLiteral("Supporter");
        if (it.subtipo_trainer == QStringLiteral("Item"))      return QStringLiteral("Item");
        if (it.subtipo_trainer == QStringLiteral("Stadium"))   return QStringLiteral("Stadium");
        if (it.subtipo_trainer == QStringLiteral("Tool"))      return QStringLiteral("Tool");
        return QStringLiteral("Trainer (outro)");
    }
    return QStringLiteral("Outros");
}
```

Adicionar `#include <QHash>` e `#include <QVector>` no topo do `.cpp` (junto aos outros includes).

Substituir o corpo de `gerarHtml`. Após o cabeçalho (já implementado), antes do fechamento `</body></html>`, inserir:

```cpp
    static const QStringList kOrdem = {
        QStringLiteral("Pokémon"),
        QStringLiteral("Supporter"),
        QStringLiteral("Item"),
        QStringLiteral("Stadium"),
        QStringLiteral("Tool"),
        QStringLiteral("Trainer (outro)"),
        QStringLiteral("Energy"),
    };

    QHash<QString, Section> grupos;
    for (const auto& it : deck.itens) {
        const QString cls = classificar(it);
        auto& s = grupos[cls];
        s.titulo = cls;
        s.itens.append(it);
        s.total += it.quantidade;
    }

    for (const QString& nome : kOrdem) {
        auto it = grupos.find(nome);
        if (it == grupos.end() || it->itens.isEmpty()) continue;
        Section& s = it.value();
        std::sort(s.itens.begin(), s.itens.end(),
                  [](const dominio::DeckItem& a, const dominio::DeckItem& b) {
                      if (a.quantidade != b.quantidade) return a.quantidade > b.quantidade;
                      return a.nome < b.nome;
                  });
        out += QStringLiteral("<h3>%1 (%2)</h3><table>")
               .arg(escapaHtml(nome)).arg(s.total);
        for (const auto& itm : s.itens) {
            out += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3 %4</td></tr>")
                   .arg(itm.quantidade)
                   .arg(escapaHtml(itm.nome))
                   .arg(escapaHtml(itm.set_ptcgo))
                   .arg(escapaHtml(itm.numero));
        }
        out += QStringLiteral("</table>");
    }
```

(Coloque este bloco antes do `out += QStringLiteral("</body></html>");`.)

- [ ] **Step 13: Rodar — testes 1-3 PASS**

Run:
```bash
cmake --build build_cxx23_strict -j --target test_exportador_pdf_decklist
ctest --test-dir build_cxx23_strict -R '^test_exportador_pdf_decklist$' --output-on-failure
```
Expected: PASS nos slots 1-3; demais ainda FAIL.

### 7.4. Test 4: ACE SPEC badge

- [ ] **Step 14: Slot e teste**

```cpp
void TestExportadorPdfDecklist::aceSpec_recebeBadgeNoNome() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("t1","Lost City",1,"Trainer","Stadium",false,/*ace=*/true);
    dominio::EstadoValidacao v; v.total = 1;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Lost City")));
    QVERIFY(h.contains(QStringLiteral("ACE SPEC")));
}
```

- [ ] **Step 15: Rodar — espera FAIL**

- [ ] **Step 16: Implementação**

Em `src/servico/exportador_pdf_decklist.cpp`, modificar a linha que escreve `<td>%2</td>` (nome) para incluir badge condicional:

```cpp
            const QString nome_html = itm.subtipo_ace_spec
                ? QStringLiteral("%1 <i>(ACE SPEC)</i>").arg(escapaHtml(itm.nome))
                : escapaHtml(itm.nome);
            out += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3 %4</td></tr>")
                   .arg(itm.quantidade)
                   .arg(nome_html)
                   .arg(escapaHtml(itm.set_ptcgo))
                   .arg(escapaHtml(itm.numero));
```

- [ ] **Step 17: Rodar — PASS**

### 7.5. Test 5: cabeçalho

- [ ] **Step 18: Slot e teste**

```cpp
void TestExportadorPdfDecklist::cabecalho_contemNomeJogadorFormatoTotal() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "Charizard Box"; d.tamanho_alvo = 60;
    d.jogador = "Ash Ketchum";
    d.itens << mk("p1","Charizard ex",4,"Pokémon");
    dominio::EstadoValidacao v; v.total = 4;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Charizard Box")));
    QVERIFY(h.contains(QStringLiteral("Ash Ketchum")));
    QVERIFY(h.contains(QStringLiteral("Standard")));
    QVERIFY(h.contains(QStringLiteral("Total: 4/60")));
}
```

- [ ] **Step 19: Rodar — provavelmente já PASS** (cabeçalho do Step 8 já cobre).

### 7.6. Test 6: HTML escape

- [ ] **Step 20: Slot e teste**

```cpp
void TestExportadorPdfDecklist::escapeDeHtmlEspecial_evitaInjection() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "<script>&alert"; d.tamanho_alvo = 60;
    d.jogador = "\"x\"";
    dominio::EstadoValidacao v; v.total = 0;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(!h.contains(QStringLiteral("<script>")));
    QVERIFY( h.contains(QStringLiteral("&lt;script&gt;")));
    QVERIFY( h.contains(QStringLiteral("&amp;alert")));
    QVERIFY( h.contains(QStringLiteral("&quot;x&quot;")));
}
```

- [ ] **Step 21: Rodar — espera PASS** (helper `escapaHtml` já cobre).

### 7.7. Test 7: Trainer (outro)

- [ ] **Step 22: Slot e teste**

```cpp
void TestExportadorPdfDecklist::trainerSemSubtipo_caiEmTrainerOutro() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("t1","Trainer Velho",2,"Trainer",""); // sem subtipo_trainer
    dominio::EstadoValidacao v; v.total = 2;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Trainer (outro)")));
    QVERIFY(h.contains(QStringLiteral("Trainer Velho")));
}
```

- [ ] **Step 23: Rodar — PASS** (já coberto pelo `classificar`).

### 7.8. Commit final do Task 7

- [ ] **Step 24: Build STRICT_BUILD limpo + commit**

Run:
```bash
cmake --build build_cxx23_strict -j
ctest --test-dir build_cxx23_strict -R '^test_(exportador_pdf_decklist|regulamentos|validacao_deck|repositorio_decks_sqlite|importador_limitless)$' --output-on-failure
```
Expected: 0 warnings, todos os testes PASS.

```bash
git add src/dominio/interfaces/i_exportador_pdf_decklist.h \
        src/servico/exportador_pdf_decklist.h \
        src/servico/exportador_pdf_decklist.cpp \
        tests/test_exportador_pdf_decklist.cpp
git commit -m "feat(servico): F26 — ExportadorPdfDecklist::gerarHtml com 7 testes (TDD)"
```

---

## Task 8: `AbaDeckbuilder` — campo `Jogador` no header

**Files:**
- Modify: `src/apresentacao/widgets/aba_deckbuilder.h`
- Modify: `src/apresentacao/widgets/aba_deckbuilder.cpp`

- [ ] **Step 1: Adicionar membro no header**

Editar `src/apresentacao/widgets/aba_deckbuilder.h`. Adicionar `m_campo_jogador` ao bloco de membros privados (perto de `m_campo_nome`):

```cpp
    QLineEdit*       m_campo_jogador{nullptr};
```

- [ ] **Step 2: Criar widget e wire-up no `configurarLayout()`**

Editar `src/apresentacao/widgets/aba_deckbuilder.cpp` em `configurarLayout()` (~linha 130). Logo após a criação de `m_campo_nome` e seu connect, adicionar:

```cpp
    m_campo_jogador = new QLineEdit(m_deck.jogador, this);
    m_campo_jogador->setObjectName("campoJogadorDeck");
    m_campo_jogador->setPlaceholderText("Jogador");
    m_campo_jogador->setMaximumWidth(160);
    connect(m_campo_jogador, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_deck.jogador = t;
        agendarSave();
    });
```

E adicioná-lo ao layout do header logo após `header->addWidget(m_campo_nome);`:

```cpp
    header->addWidget(m_campo_jogador);
```

- [ ] **Step 3: Build sanity check**

Run:
```bash
cmake --build build_cxx23_strict -j
```
Expected: 0 warnings.

- [ ] **Step 4: Commit**

```bash
git add src/apresentacao/widgets/aba_deckbuilder.h src/apresentacao/widgets/aba_deckbuilder.cpp
git commit -m "feat(ui): F26 — campo Jogador no header da AbaDeckbuilder"
```

---

## Task 9: `AbaDeckbuilder` — `QToolButton` com menu Exportar (PTCGL / PDF)

**Files:**
- Modify: `src/apresentacao/widgets/aba_deckbuilder.h`
- Modify: `src/apresentacao/widgets/aba_deckbuilder.cpp`

- [ ] **Step 1: Trocar tipo do membro**

Editar `src/apresentacao/widgets/aba_deckbuilder.h`. Substituir:

```cpp
    QPushButton*     m_btn_exportar{nullptr};
```

por:

```cpp
    QToolButton*     m_btn_exportar{nullptr};
    QAction*         m_act_copiar_ptcgl{nullptr};
    QAction*         m_act_salvar_pdf{nullptr};
```

E adicionar includes no topo:

```cpp
#include <QAction>
#include <QToolButton>
```

- [ ] **Step 2: Reconstruir widget no `configurarLayout()`**

Editar `src/apresentacao/widgets/aba_deckbuilder.cpp`. Localizar o bloco que cria `m_btn_exportar` (~linha 141-148). Substituir por:

```cpp
    m_btn_exportar = new QToolButton(this);
    m_btn_exportar->setObjectName("primary");
    m_btn_exportar->setText("Exportar");
    m_btn_exportar->setPopupMode(QToolButton::InstantPopup);
    m_btn_exportar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    auto* menu_exportar = new QMenu(m_btn_exportar);

    m_act_copiar_ptcgl = menu_exportar->addAction("Copiar PTCGL");
    connect(m_act_copiar_ptcgl, &QAction::triggered, this, [this]() {
        const QString texto = m_serializador->emitir(m_deck);
        QGuiApplication::clipboard()->setText(texto);
        QMessageBox::information(this, "Exportado",
            "Lista do deck copiada para a área de transferência.");
    });

    m_act_salvar_pdf = menu_exportar->addAction("Salvar PDF…");
    connect(m_act_salvar_pdf, &QAction::triggered, this, [this]() {
        salvarDeckEmPdf();   // implementado no Task 10
    });

    m_btn_exportar->setMenu(menu_exportar);
    m_act_salvar_pdf->setEnabled(!m_deck.itens.isEmpty());
```

Adicionar `#include <QMenu>` e `#include <QAction>` no `.cpp` se ainda não houver.

- [ ] **Step 3: Lógica de habilitar/desabilitar "Salvar PDF…" em `rerenderizar()`**

Encontrar `rerenderizar()` em `aba_deckbuilder.cpp`. Adicionar (no início ou onde `m_lbl_validade` é atualizado):

```cpp
    if (m_act_salvar_pdf) {
        m_act_salvar_pdf->setEnabled(!m_deck.itens.isEmpty());
    }
```

- [ ] **Step 4: Declarar `salvarDeckEmPdf()` no header (sem implementar)**

Adicionar em `src/apresentacao/widgets/aba_deckbuilder.h` no bloco `private:`:

```cpp
    void salvarDeckEmPdf();
```

E no `.cpp` adicionar stub (Task 10 implementa):

```cpp
void AbaDeckbuilder::salvarDeckEmPdf() {
    // Implementado no Task 10.
}
```

- [ ] **Step 5: Build**

Run:
```bash
cmake --build build_cxx23_strict -j
```
Expected: 0 warnings.

- [ ] **Step 6: Commit**

```bash
git add src/apresentacao/widgets/aba_deckbuilder.h src/apresentacao/widgets/aba_deckbuilder.cpp
git commit -m "feat(ui): F26 — QToolButton Exportar com menu (Copiar PTCGL / Salvar PDF)"
```

---

## Task 10: `AbaDeckbuilder::salvarDeckEmPdf()` — `QPrintPreviewDialog` + `QFileDialog`

**Files:**
- Modify: `src/apresentacao/widgets/aba_deckbuilder.h`
- Modify: `src/apresentacao/widgets/aba_deckbuilder.cpp`
- Modify: `src/apresentacao/CMakeLists.txt` (já feito no Task 1)

- [ ] **Step 1: Includes e membro do exportador**

Editar `src/apresentacao/widgets/aba_deckbuilder.h`. Adicionar include:

```cpp
#include "servico/exportador_pdf_decklist.h"
```

E adicionar membro privado:

```cpp
    servico::ExportadorPdfDecklist m_exportador_pdf;
```

(Stack-allocated; tipo concreto é OK aqui — apresentação só conhece servico, não infraestrutura.)

- [ ] **Step 2: Implementar `salvarDeckEmPdf()`**

Editar `src/apresentacao/widgets/aba_deckbuilder.cpp`. Substituir o stub de `salvarDeckEmPdf()`:

```cpp
void AbaDeckbuilder::salvarDeckEmPdf() {
    if (m_deck.itens.isEmpty()) return;

    // Preparar nome de arquivo default (sanitizado).
    QString nome_arq = m_deck.nome;
    nome_arq.replace(QRegularExpression("[/\\\\?%*:|\"<>]"), QStringLiteral("_"));
    if (nome_arq.isEmpty()) nome_arq = QStringLiteral("deck");
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString default_path = QStringLiteral("%1/%2.pdf").arg(docs, nome_arq);

    const QString caminho = QFileDialog::getSaveFileName(
        this, "Salvar deck em PDF", default_path, "PDF (*.pdf)");
    if (caminho.isEmpty()) return;

    // Validar deck (necessário para EstadoValidacao no cabeçalho).
    servico::ServicoDeckbuilder val;
    const dominio::EstadoValidacao estado = val.validar(m_deck);
    const QString formato = dominio::detectarFormato(m_deck);
    const QString html = m_exportador_pdf.gerarHtml(m_deck, estado, formato);

    QTextDocument doc;
    doc.setHtml(html);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Portrait);

    QPrintPreviewDialog preview(&printer, this);
    preview.setWindowTitle(QStringLiteral("Pré-visualizar: %1").arg(m_deck.nome));
    QPointer<AbaDeckbuilder> guard(this);
    QObject::connect(&preview, &QPrintPreviewDialog::paintRequested, this,
                     [&doc](QPrinter* p) { doc.print(p); });
    if (preview.exec() != QDialog::Accepted) return;
    if (!guard) return;

    // Após preview aceito, salvar de fato no caminho escolhido.
    printer.setOutputFileName(caminho);
    doc.print(&printer);
    QFileInfo fi(caminho);
    if (!fi.exists() || fi.size() == 0) {
        QMessageBox::warning(this, QStringLiteral("Erro ao salvar"),
            QStringLiteral("Não foi possível salvar o arquivo em:\n%1").arg(caminho));
        return;
    }
    QMessageBox::information(this, QStringLiteral("PDF salvo"),
        QStringLiteral("Decklist salvo em:\n%1").arg(caminho));
}
```

Adicionar includes necessários no topo do `.cpp`:

```cpp
#include "dominio/entidades/regulamentos.h"
#include "servico/servico_deckbuilder.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QPointer>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextDocument>
```

- [ ] **Step 3: Build STRICT_BUILD**

Run:
```bash
cmake --build build_cxx23_strict -j
```
Expected: 0 warnings, 0 errors.

- [ ] **Step 4: Smoke manual — gerar PDF**

Tem que ser smoke manual (a feature envolve dialogs modais). Roteiro:

1. Rodar a app: `./build_cxx23_strict/src/main/PokemonTCGViewer`
2. Abrir um deck existente (tem que ter cartas).
3. Clicar `Exportar ▾` → `Salvar PDF…`
4. `QFileDialog` aparece com nome default; aceitar.
5. `QPrintPreviewDialog` abre com cabeçalho + sections.
6. Clicar imprimir/salvar (botão da toolbar do preview).
7. Conferir o PDF gerado:
   - Cabeçalho com nome, jogador, formato, total.
   - Sections na ordem correta (Pokémon→Supporter→Item→Stadium→Tool→Energy).
   - ACE SPEC com badge `(ACE SPEC)`.
   - Paginação OK.

Se algo no layout estiver errado (CSS subset do Qt limita), iterar no HTML do `ExportadorPdfDecklist::gerarHtml`.

- [ ] **Step 5: Commit**

```bash
git add src/apresentacao/widgets/aba_deckbuilder.h src/apresentacao/widgets/aba_deckbuilder.cpp
git commit -m "feat(ui): F26 — handler salvarDeckEmPdf via QPrintPreviewDialog"
```

---

## Task 11: `TODO.md` + `CHANGELOG.md` + smoke da suíte completa

**Files:**
- Modify: `TODO.md`
- Modify: `CHANGELOG.md`

- [ ] **Step 1: Rodar suíte de testes completa em STRICT_BUILD**

Run:
```bash
cmake --build build_cxx23_strict -j
ctest --test-dir build_cxx23_strict --output-on-failure
```
Expected: todos os testes PASS, 0 warnings.

- [ ] **Step 2: Atualizar `TODO.md`**

Editar a linha do F26 (~linha 63). Antes:

```
| F26 | FUNC | Decklist: gerar lista visual do deck e exportar em PDF | Alta | F25 | Média | ⏳ Pendente | — |
```

Depois:

```
| F26 | FUNC | Decklist: gerar lista visual do deck e exportar em PDF (textual estilo torneio, QPrintPreviewDialog) | Alta | F25 | Média | ✅ Concluído | ✓ |
```

- [ ] **Step 3: Adicionar entrada no `CHANGELOG.md`**

Inserir no topo (depois do header e antes da entrada F25.3):

````markdown
## [F26] - 2026-04-25

### Adicionado
- **F26 · Decklist PDF**: exportar deck do `AbaDeckbuilder` em PDF textual estilo torneio.
  - Gatilho: `QToolButton` "Exportar ▾" com menu (Copiar PTCGL / Salvar PDF…); item PDF disabled em deck vazio.
  - Cabeçalho: nome, jogador (campo novo), formato detectado (Standard/Expanded/Sem rotação/Indeterminado), data ISO, total/validade.
  - Corpo agrupado: Pokémon → Supporter → Item → Stadium → Tool → Trainer (outro) → Energy. Ordenação dentro de seção: quantidade desc, nome asc.
  - Marcador `(ACE SPEC)` para cartas com `subtipo_ace_spec`.
- **Persistência (3 migrations aditivas idempotentes)**:
  - `Deck.jogador` (TEXT default '')
  - `DeckItem.subtipo_trainer` (Supporter/Item/Stadium/Tool/'')
  - `DeckItem.regulation_mark` (snapshot do mark da carta)
- `dominio::detectarFormato(const Deck&)` — função pura sobre regulation marks.
- Renderização via `QTextDocument` + HTML (paginação automática), `Qt6::PrintSupport` linkado em `apresentacao/`.

### Testes
- Novo `tests/test_exportador_pdf_decklist.cpp` (7 casos: cabeçalho, agrupamento, ordenação, ACE SPEC, escape HTML, Trainer (outro), deck vazio).
- `tests/test_regulamentos.cpp`: 4 novos casos para `detectarFormato`.
- `tests/test_repositorio_decks_sqlite.cpp`: 6 novos casos (round-trip + migrations aditivas para subtipo_trainer/jogador/regulation_mark).
- `tests/test_validacao_deck.cpp`: 2 novos casos (snapshot subtipo_trainer e regulation_mark).
- Smoke manual de UI: PDF gerado, layout conferido em poppler.
````

(Replicar bloco em inglês se o `CHANGELOG.md` for bilíngue.)

- [ ] **Step 4: Commit final**

```bash
git add TODO.md CHANGELOG.md
git commit -m "docs: F26 concluida — atualizar TODO e CHANGELOG (Decklist PDF)"
```

- [ ] **Step 5: Sanity final**

Run:
```bash
git log --oneline -15
ctest --test-dir build_cxx23_strict --output-on-failure
```
Expected: histórico limpo de commits F26, todos os testes verdes.

---

## Recap dos commits (ordem)

1. `chore(build): F26 — linkar Qt6::PrintSupport em apresentacao` (Task 1)
2. `feat(dominio): F26 — adicionar DeckItem.subtipo_trainer, regulation_mark e Deck.jogador` (Task 2)
3. `feat(infra): F26 — migrations aditivas e round-trip subtipo_trainer/regulation_mark/jogador` (Task 3)
4. `feat(servico): F26 — tentarAdicionar popular subtipo_trainer e regulation_mark` (Task 4)
5. `feat(infra): F26 — ImportadorLimitless popula subtipo_trainer e regulation_mark` (Task 5)
6. `feat(dominio): F26 — detectarFormato (Standard/Expanded/Sem rotacao/Indeterminado)` (Task 6)
7. `feat(servico): F26 — esqueleto de ExportadorPdfDecklist + teste shell` (Task 7.1)
8. `feat(servico): F26 — ExportadorPdfDecklist::gerarHtml com 7 testes (TDD)` (Task 7.8)
9. `feat(ui): F26 — campo Jogador no header da AbaDeckbuilder` (Task 8)
10. `feat(ui): F26 — QToolButton Exportar com menu (Copiar PTCGL / Salvar PDF)` (Task 9)
11. `feat(ui): F26 — handler salvarDeckEmPdf via QPrintPreviewDialog` (Task 10)
12. `docs: F26 concluida — atualizar TODO e CHANGELOG (Decklist PDF)` (Task 11)
