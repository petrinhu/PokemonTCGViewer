# F25 — Deckbuilder Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implementar o MVP do Deckbuilder (F25) — múltiplos decks nomeados em SQLite, editor com auto-save, exportar/importar PTCGL oficial, validação visual de 60 cartas, regra ≤4 cópias com isenção de energia básica.

**Architecture:** 4 camadas conforme CONTRACT.md §5.3. Domínio expõe entidades puras (`Deck`, `DeckItem`, `EstadoValidacao`) e interfaces (`IRepositorioDecks`, `IServicoDeckbuilder`, `ISerializadorPtcgl`). Serviço orquestra regras. Infraestrutura persiste no SQLite existente. Apresentação usa duas abas (`AbaDecks` hub + `AbaDeckbuilder` editor) com mutação centralizada num `PopoverCarta`. Sem reserva (vai pra F25.1).

**Tech Stack:** C++23, Qt 6 (Core/Widgets/Sql/Test), SQLite via QSqlDatabase, CMake 3.16+. Build canônico em `build_cxx23_strict/` com `-DSTRICT_BUILD=ON`. TDD test-first via QtTest, com `QTEST_APPLESS_MAIN` para domínio/serviço/repositório e `QTEST_MAIN` para widgets.

**Convenções:** snake_case para arquivos, PascalCase para classes, camelCase para métodos, `m_` para membros, pt-br nos identificadores. Cada commit tem mensagem Conventional Commits em pt-br.

**Verificação contínua:**
- Build após cada Task: `cmake --build build_cxx23_strict -j$(nproc)`
- Testes: `cd build_cxx23_strict && ctest --output-on-failure`
- App rodando: `./build_cxx23_strict/src/main/PokemonTCGViewer`

---

## Task 1: Entidades de domínio (Deck, DeckItem, EstadoValidacao)

**Files:**
- Create: `src/dominio/entidades/deck_item.h`
- Create: `src/dominio/entidades/estado_validacao_deck.h`
- Create: `src/dominio/entidades/deck.h`

Sem testes — structs puros.

- [ ] **Step 1: Criar `deck_item.h`**

```cpp
#pragma once

#include <QString>

namespace dominio {

// Snapshot de uma carta dentro de um deck. Os campos `nome`, `set_ptcgo`,
// `numero`, `supertipo` e `subtipo_basic` são preenchidos no momento da
// adição e ficam preservados mesmo se o cache de cartas for limpo.
// Permite exportar PTCGL offline.
struct DeckItem {
    QString carta_id_api;      // ex: "sv1-25"
    QString nome;              // snapshot
    QString set_ptcgo;         // snapshot, ex: "PAL"
    QString numero;            // snapshot, ex: "191"
    QString supertipo;         // "Pokémon" | "Trainer" | "Energy"
    bool    subtipo_basic{false};
    int     quantidade{0};
};

} // namespace dominio
```

- [ ] **Step 2: Criar `estado_validacao_deck.h`**

```cpp
#pragma once

#include <QString>
#include <QStringList>

namespace dominio {

struct EstadoValidacao {
    int         total{0};
    QStringList items_acima_limite; // carta_id_api das cartas com >4 e não-básicas
    bool        completo{false};    // total == 60
    bool        valido{false};      // completo && items_acima_limite.isEmpty()
};

} // namespace dominio
```

- [ ] **Step 3: Criar `deck.h`**

```cpp
#pragma once

#include "deck_item.h"

#include <QString>
#include <QVector>

namespace dominio {

struct Deck {
    QString           id;
    QString           nome;
    qint64            criado_em{0};
    qint64            atualizado_em{0};
    QVector<DeckItem> itens;
};

} // namespace dominio
```

- [ ] **Step 4: Build do alvo `dominio`**

Run: `cmake --build build_cxx23_strict --target dominio -j$(nproc)`
Expected: build limpo (headers-only, nada a recompilar de fato).

- [ ] **Step 5: Commit**

Mensagem: `feat(dominio): F25 — entidades Deck, DeckItem, EstadoValidacao`

---

## Task 2: Interfaces de domínio

**Files:**
- Create: `src/dominio/interfaces/i_repositorio_decks.h`
- Create: `src/dominio/interfaces/i_servico_deckbuilder.h`
- Create: `src/dominio/interfaces/i_serializador_ptcgl.h`

- [ ] **Step 1: Criar `i_repositorio_decks.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"

#include <QString>
#include <QVector>
#include <optional>

namespace dominio {

class IRepositorioDecks {
public:
    virtual ~IRepositorioDecks() = default;

    virtual void                    migrar() = 0;
    virtual void                    criar(const Deck& deck) = 0;
    virtual void                    atualizar(const Deck& deck) = 0;
    virtual void                    deletar(const QString& deck_id) = 0;
    virtual std::optional<Deck>     buscar(const QString& deck_id) const = 0;
    virtual QVector<Deck>           listar() const = 0;
};

} // namespace dominio
```

- [ ] **Step 2: Criar `i_servico_deckbuilder.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/entidades/deck_item.h"
#include "dominio/entidades/estado_validacao_deck.h"
#include "dominio/entidades/carta_pokemon.h"

namespace dominio {

enum class ResultadoAdicao {
    Ok,
    LimiteAtingido
};

class IServicoDeckbuilder {
public:
    virtual ~IServicoDeckbuilder() = default;

    virtual ResultadoAdicao  tentarAdicionar(Deck& deck, const CartaPokemon& carta) = 0;
    virtual void             remover(Deck& deck, const QString& carta_id_api) = 0;
    virtual EstadoValidacao  validar(const Deck& deck) const = 0;
};

} // namespace dominio
```

- [ ] **Step 3: Criar `i_serializador_ptcgl.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"

#include <QString>
#include <variant>

namespace dominio {

struct ErroParsePtcgl {
    int     linha{0};
    QString mensagem;
};

using ResultadoParsePtcgl = std::variant<Deck, ErroParsePtcgl>;

class ISerializadorPtcgl {
public:
    virtual ~ISerializadorPtcgl() = default;

    virtual QString               emitir(const Deck& deck) const = 0;
    virtual ResultadoParsePtcgl   parsear(const QString& texto) const = 0;
};

} // namespace dominio
```

- [ ] **Step 4: Build do alvo `dominio`**

Run: `cmake --build build_cxx23_strict --target dominio -j$(nproc)`
Expected: build limpo.

- [ ] **Step 5: Commit**

Mensagem: `feat(dominio): F25 — interfaces IRepositorioDecks, IServicoDeckbuilder, ISerializadorPtcgl`

---

## Task 3: ServicoDeckbuilder com TDD (5 testes)

**Files:**
- Create: `tests/test_validacao_deck.cpp`
- Modify: `tests/CMakeLists.txt`
- Create: `src/servico/servico_deckbuilder.h`
- Create: `src/servico/servico_deckbuilder.cpp`
- Modify: `src/servico/CMakeLists.txt`

- [ ] **Step 1: RED — escrever `tests/test_validacao_deck.cpp`**

```cpp
#include "servico/servico_deckbuilder.h"
#include "dominio/entidades/deck.h"
#include "dominio/entidades/deck_item.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QTest>
#include <QObject>

namespace {
dominio::DeckItem item(const QString& id, const QString& nome, int qtd,
                       const QString& supertipo = "Pokémon", bool basica = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = "PAL"; i.numero = "1";
    i.supertipo = supertipo; i.subtipo_basic = basica; i.quantidade = qtd;
    return i;
}
dominio::Deck deckCom(std::initializer_list<dominio::DeckItem> itens) {
    dominio::Deck d; d.id = "t"; d.nome = "Teste";
    for (const auto& it : itens) d.itens.append(it);
    return d;
}
} // anon

class TestValidacaoDeck : public QObject {
    Q_OBJECT
private slots:
    void deckVazio_validar_retornaIncompleto();
    void cincoCopiasDeNaoBasica_violaLimiteDe4();
    void dezCopiasDeEnergiaBasica_naoViolaRegraDe4();
    void sessentaCartasExatas_retornaCompletoEValido();
    void cinquentaEOitoCartas_retornaIncompleto();
};

void TestValidacaoDeck::deckVazio_validar_retornaIncompleto() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({}));
    QCOMPARE(e.total, 0);
    QVERIFY(!e.completo); QVERIFY(!e.valido);
}

void TestValidacaoDeck::cincoCopiasDeNaoBasica_violaLimiteDe4() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({ item("p1", "Pikachu", 5) }));
    QVERIFY(e.items_acima_limite.contains("p1"));
    QVERIFY(!e.valido);
}

void TestValidacaoDeck::dezCopiasDeEnergiaBasica_naoViolaRegraDe4() {
    servico::ServicoDeckbuilder s;
    const auto e = s.validar(deckCom({
        item("e1", "Lightning Energy", 10, "Energy", true) }));
    QVERIFY(e.items_acima_limite.isEmpty());
}

void TestValidacaoDeck::sessentaCartasExatas_retornaCompletoEValido() {
    servico::ServicoDeckbuilder s;
    const auto d = deckCom({
        item("p1", "Pikachu", 4), item("p2", "Mew", 4), item("p3", "Iron", 4),
        item("p4", "Rotom", 4),
        item("t1", "Iono", 4, "Trainer"), item("t2", "Boss", 4, "Trainer"),
        item("t3", "Pesq", 4, "Trainer"), item("t4", "Ultra", 4, "Trainer"),
        item("t5", "Nest", 4, "Trainer"), item("t6", "Switch", 4, "Trainer"),
        item("t7", "Tool", 4, "Trainer"),
        item("e1", "Lightning Energy", 16, "Energy", true),
    });
    const auto e = s.validar(d);
    QCOMPARE(e.total, 60); QVERIFY(e.completo); QVERIFY(e.valido);
}

void TestValidacaoDeck::cinquentaEOitoCartas_retornaIncompleto() {
    servico::ServicoDeckbuilder s;
    const auto d = deckCom({ item("p1", "Pi", 4), item("e1", "L", 54, "Energy", true) });
    const auto e = s.validar(d);
    QCOMPARE(e.total, 58); QVERIFY(!e.completo);
}

QTEST_APPLESS_MAIN(TestValidacaoDeck)
#include "test_validacao_deck.moc"
```

- [ ] **Step 2: Registrar no CMake e ver RED**

Em `tests/CMakeLists.txt`, após `adicionar_teste(test_servico_paginacao ...)`, adicionar:

```cmake
adicionar_teste(test_validacao_deck test_validacao_deck.cpp)
```

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_validacao_deck -j$(nproc) 2>&1 | tail -8`
Expected: FAIL com `'servico/servico_deckbuilder.h' file not found`. RED.

- [ ] **Step 3: GREEN — criar `src/servico/servico_deckbuilder.h`**

```cpp
#pragma once

#include "dominio/interfaces/i_servico_deckbuilder.h"

namespace servico {

class ServicoDeckbuilder : public dominio::IServicoDeckbuilder {
public:
    dominio::ResultadoAdicao tentarAdicionar(dominio::Deck& deck,
                                              const dominio::CartaPokemon& carta) override;
    void                     remover(dominio::Deck& deck,
                                      const QString& carta_id_api) override;
    dominio::EstadoValidacao validar(const dominio::Deck& deck) const override;
};

} // namespace servico
```

- [ ] **Step 4: GREEN — criar `src/servico/servico_deckbuilder.cpp`**

```cpp
#include "servico_deckbuilder.h"

namespace servico {

namespace {
bool ehBasica(const dominio::DeckItem& it) {
    return it.subtipo_basic && it.supertipo == QStringLiteral("Energy");
}
} // anon

dominio::ResultadoAdicao ServicoDeckbuilder::tentarAdicionar(
    dominio::Deck& deck, const dominio::CartaPokemon& carta)
{
    const bool basica = carta.supertipo == QStringLiteral("Energy")
                     && carta.subtipos.contains(QStringLiteral("Basic"));

    for (auto& it : deck.itens) {
        if (it.carta_id_api == carta.id) {
            if (it.quantidade >= 4 && !basica) return dominio::ResultadoAdicao::LimiteAtingido;
            it.quantidade += 1;
            return dominio::ResultadoAdicao::Ok;
        }
    }
    dominio::DeckItem novo;
    novo.carta_id_api  = carta.id;
    novo.nome          = carta.nome;
    novo.set_ptcgo     = carta.colecao_ptcgo;
    novo.numero        = carta.numero;
    novo.supertipo     = carta.supertipo;
    novo.subtipo_basic = basica;
    novo.quantidade    = 1;
    deck.itens.append(novo);
    return dominio::ResultadoAdicao::Ok;
}

void ServicoDeckbuilder::remover(dominio::Deck& deck, const QString& carta_id_api)
{
    for (int i = 0; i < deck.itens.size(); ++i) {
        if (deck.itens[i].carta_id_api == carta_id_api) {
            if (--deck.itens[i].quantidade <= 0) deck.itens.removeAt(i);
            return;
        }
    }
}

dominio::EstadoValidacao ServicoDeckbuilder::validar(const dominio::Deck& deck) const
{
    dominio::EstadoValidacao e;
    for (const auto& it : deck.itens) {
        e.total += it.quantidade;
        if (it.quantidade > 4 && !ehBasica(it)) e.items_acima_limite << it.carta_id_api;
    }
    e.completo = (e.total == 60);
    e.valido   = e.completo && e.items_acima_limite.isEmpty();
    return e;
}

} // namespace servico
```

- [ ] **Step 5: Atualizar `src/servico/CMakeLists.txt`**

Acrescentar `servico_deckbuilder.cpp` à lista do `add_library(servico STATIC ...)`.

- [ ] **Step 6: GREEN — build e rodar**

Run: `cmake --build build_cxx23_strict --target test_validacao_deck -j$(nproc) && ./build_cxx23_strict/tests/test_validacao_deck`
Expected: `Totals: 5 passed, 0 failed`.

- [ ] **Step 7: Build app inteiro pra confirmar zero regressões**

Run: `cmake --build build_cxx23_strict -j$(nproc) 2>&1 | tail -5`
Expected: `[100%] Built target PokemonTCGViewer`.

- [ ] **Step 8: Commit**

Mensagem: `feat(servico): F25 — ServicoDeckbuilder com regra de 4 e validação 60`

---

## Task 4: SerializadorPtcgl com TDD (4 testes)

**Files:**
- Create: `tests/test_serializador_ptcgl.cpp`
- Modify: `tests/CMakeLists.txt`
- Create: `src/servico/serializador_ptcgl.h`
- Create: `src/servico/serializador_ptcgl.cpp`
- Modify: `src/servico/CMakeLists.txt`

- [ ] **Step 1: RED — escrever `tests/test_serializador_ptcgl.cpp`**

```cpp
#include "servico/serializador_ptcgl.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QObject>

namespace {

dominio::DeckItem mk(const QString& id, const QString& nome, const QString& set,
                     const QString& numero, const QString& supertipo, int qtd,
                     bool basica = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = set; i.numero = numero;
    i.supertipo = supertipo; i.subtipo_basic = basica; i.quantidade = qtd;
    return i;
}

dominio::Deck deckCanonico() {
    dominio::Deck d; d.id = "x"; d.nome = "Canonico";
    d.itens = {
        mk("a", "Pikachu ex", "PAL", "191", "Pokémon", 4),
        mk("b", "Mew ex",     "MEW", "161", "Pokémon", 3),
        mk("c", "Budew",      "PRE", "4",   "Pokémon", 2),
        mk("d", "Iono",       "PAL", "91",  "Trainer", 4),
        mk("e", "Boss's Orders","PAL","9",  "Trainer", 4),
        mk("f", "Lightning Energy","SVE","8","Energy", 10, true),
    };
    return d;
}

const QString TEXTO_CANONICO = QStringLiteral(
    "Pokémon: 9\n"
    "4 Pikachu ex PAL 191\n"
    "3 Mew ex MEW 161\n"
    "2 Budew PRE 4\n"
    "\n"
    "Trainer: 8\n"
    "4 Iono PAL 91\n"
    "4 Boss's Orders PAL 9\n"
    "\n"
    "Energy: 10\n"
    "10 Lightning Energy SVE 8\n"
    "\n"
    "Total Cards: 27\n"
);

} // anon

class TestSerializadorPtcgl : public QObject {
    Q_OBJECT
private slots:
    void emitir_deckCompleto_geraFormatoOficialEsperado();
    void parsear_textoOficial_retornaDeckIdentico();
    void parsear_linhaInvalida_retornaErroComLinha();
    void parsear_quantidadeDeBasicaIlimitada_aceita();
};

void TestSerializadorPtcgl::emitir_deckCompleto_geraFormatoOficialEsperado() {
    servico::SerializadorPtcgl s;
    QCOMPARE(s.emitir(deckCanonico()), TEXTO_CANONICO);
}

void TestSerializadorPtcgl::parsear_textoOficial_retornaDeckIdentico() {
    servico::SerializadorPtcgl s;
    const auto r = s.parsear(TEXTO_CANONICO);
    auto* deck = std::get_if<dominio::Deck>(&r);
    QVERIFY2(deck, "parser deveria ter retornado um Deck");
    QCOMPARE(deck->itens.size(), 6);
    QCOMPARE(s.emitir(*deck), TEXTO_CANONICO);
}

void TestSerializadorPtcgl::parsear_linhaInvalida_retornaErroComLinha() {
    servico::SerializadorPtcgl s;
    const QString texto = QStringLiteral(
        "Pokémon: 4\n4 Pikachu ex PAL 191\nlinha invalida sem padrão\n");
    const auto r = s.parsear(texto);
    auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r);
    QVERIFY2(erro, "parser deveria ter retornado erro");
    QCOMPARE(erro->linha, 3);
}

void TestSerializadorPtcgl::parsear_quantidadeDeBasicaIlimitada_aceita() {
    servico::SerializadorPtcgl s;
    const QString texto = QStringLiteral(
        "Energy: 15\n15 Lightning Energy SVE 8\n\nTotal Cards: 15\n");
    const auto r = s.parsear(texto);
    auto* deck = std::get_if<dominio::Deck>(&r);
    QVERIFY(deck);
    QCOMPARE(deck->itens.size(), 1);
    QCOMPARE(deck->itens[0].quantidade, 15);
}

QTEST_APPLESS_MAIN(TestSerializadorPtcgl)
#include "test_serializador_ptcgl.moc"
```

- [ ] **Step 2: Registrar no CMake e ver RED**

Em `tests/CMakeLists.txt`:

```cmake
adicionar_teste(test_serializador_ptcgl test_serializador_ptcgl.cpp)
```

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_serializador_ptcgl -j$(nproc) 2>&1 | tail -8`
Expected: FAIL com `'serializador_ptcgl.h' file not found`.

- [ ] **Step 3: GREEN — criar `src/servico/serializador_ptcgl.h`**

```cpp
#pragma once

#include "dominio/interfaces/i_serializador_ptcgl.h"

namespace servico {

class SerializadorPtcgl : public dominio::ISerializadorPtcgl {
public:
    QString                       emitir(const dominio::Deck& deck) const override;
    dominio::ResultadoParsePtcgl  parsear(const QString& texto) const override;
};

} // namespace servico
```

- [ ] **Step 4: GREEN — criar `src/servico/serializador_ptcgl.cpp`**

```cpp
#include "serializador_ptcgl.h"

#include <QRegularExpression>
#include <QStringList>

namespace servico {

namespace {
QString supertipoDoRotulo(const QString& rotulo) {
    if (rotulo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (rotulo == QStringLiteral("Trainer")) return QStringLiteral("Trainer");
    return QStringLiteral("Energy");
}
} // anon

QString SerializadorPtcgl::emitir(const dominio::Deck& deck) const
{
    QStringList linhasPokemon, linhasTrainer, linhasEnergy;
    int totPokemon = 0, totTrainer = 0, totEnergy = 0;

    for (const auto& it : deck.itens) {
        const QString linha = QString("%1 %2 %3 %4")
            .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
        if (it.supertipo == QStringLiteral("Pokémon"))
            { linhasPokemon << linha; totPokemon += it.quantidade; }
        else if (it.supertipo == QStringLiteral("Trainer"))
            { linhasTrainer << linha; totTrainer += it.quantidade; }
        else
            { linhasEnergy << linha; totEnergy += it.quantidade; }
    }

    QStringList saida;
    if (!linhasPokemon.isEmpty()) {
        saida << QString("Pokémon: %1").arg(linhasPokemon.size());
        saida += linhasPokemon;
        saida << QString();
    }
    if (!linhasTrainer.isEmpty()) {
        saida << QString("Trainer: %1").arg(linhasTrainer.size());
        saida += linhasTrainer;
        saida << QString();
    }
    if (!linhasEnergy.isEmpty()) {
        saida << QString("Energy: %1").arg(linhasEnergy.size());
        saida += linhasEnergy;
        saida << QString();
    }
    saida << QString("Total Cards: %1").arg(totPokemon + totTrainer + totEnergy);
    saida << QString();
    return saida.join("\n");
}

dominio::ResultadoParsePtcgl SerializadorPtcgl::parsear(const QString& texto) const
{
    dominio::Deck deck;
    deck.nome = QStringLiteral("Importado");

    static const QRegularExpression reCabecalho(R"(^(Pokémon|Trainer|Energy):\s*\d+\s*$)");
    static const QRegularExpression reItem(R"(^(\d+)\s+(.+?)\s+([A-Z0-9]+)\s+([A-Za-z0-9]+)\s*$)");
    static const QRegularExpression reTotal(R"(^Total Cards:\s*\d+\s*$)");

    QString supertipoAtual = QStringLiteral("Pokémon");
    const QStringList linhas = texto.split('\n');
    for (int i = 0; i < linhas.size(); ++i) {
        const QString linha = linhas[i].trimmed();
        if (linha.isEmpty()) continue;
        if (auto m = reCabecalho.match(linha); m.hasMatch()) {
            supertipoAtual = supertipoDoRotulo(m.captured(1));
            continue;
        }
        if (reTotal.match(linha).hasMatch()) continue;

        auto m = reItem.match(linha);
        if (!m.hasMatch())
            return dominio::ErroParsePtcgl{ i + 1,
                QStringLiteral("linha não reconhecida: ") + linha };

        dominio::DeckItem it;
        it.carta_id_api  = m.captured(3).toLower() + "-" + m.captured(4);
        it.quantidade    = m.captured(1).toInt();
        it.nome          = m.captured(2).trimmed();
        it.set_ptcgo     = m.captured(3);
        it.numero        = m.captured(4);
        it.supertipo     = supertipoAtual;
        it.subtipo_basic = (supertipoAtual == QStringLiteral("Energy")
                            && it.set_ptcgo == QStringLiteral("SVE"));
        deck.itens.append(it);
    }
    return deck;
}

} // namespace servico
```

- [ ] **Step 5: Atualizar `src/servico/CMakeLists.txt`** acrescentando `serializador_ptcgl.cpp`.

- [ ] **Step 6: GREEN — build e rodar**

Run: `cmake --build build_cxx23_strict --target test_serializador_ptcgl -j$(nproc) && ./build_cxx23_strict/tests/test_serializador_ptcgl`
Expected: `Totals: 4 passed, 0 failed`.

- [ ] **Step 7: Commit**

Mensagem: `feat(servico): F25 — SerializadorPtcgl com round-trip do formato oficial`

---

## Task 5: RepositorioDecksSqlite com TDD (4 testes)

**Files:**
- Create: `tests/test_repositorio_decks_sqlite.cpp`
- Modify: `tests/CMakeLists.txt` (e adicionar `Qt6::Sql` à função `adicionar_teste`)
- Create: `src/infraestrutura/repositorios/repositorio_decks_sqlite.h`
- Create: `src/infraestrutura/repositorios/repositorio_decks_sqlite.cpp`
- Modify: `src/infraestrutura/CMakeLists.txt`

- [ ] **Step 1: RED — escrever `tests/test_repositorio_decks_sqlite.cpp`**

```cpp
#include "infraestrutura/repositorios/repositorio_decks_sqlite.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QObject>

namespace {
dominio::Deck deckPequeno(const QString& id, const QString& nome) {
    dominio::Deck d; d.id = id; d.nome = nome;
    d.criado_em = d.atualizado_em = 1700000000000;
    dominio::DeckItem it;
    it.carta_id_api = "pal-191"; it.nome = "Pikachu ex";
    it.set_ptcgo = "PAL"; it.numero = "191";
    it.supertipo = "Pokémon"; it.subtipo_basic = false; it.quantidade = 4;
    d.itens << it;
    return d;
}
} // anon

class TestRepositorioDecksSqlite : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();
    void criar_deck_persisteELista();
    void atualizar_substituiItens();
    void deletar_remove_emCascata();
    void migrar_idempotente();
private:
    QSqlDatabase m_db;
};

void TestRepositorioDecksSqlite::initTestCase() {
    m_db = QSqlDatabase::addDatabase("QSQLITE", "test_decks");
    m_db.setDatabaseName(":memory:");
    QVERIFY(m_db.open());
}
void TestRepositorioDecksSqlite::cleanup() {
    QSqlQuery q(m_db);
    q.exec("DROP TABLE IF EXISTS deck_cartas");
    q.exec("DROP TABLE IF EXISTS decks");
}
void TestRepositorioDecksSqlite::criar_deck_persisteELista() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.criar(deckPequeno("d1", "Pikachu Box"));
    const auto lista = repo.listar();
    QCOMPARE(lista.size(), 1);
    QCOMPARE(lista[0].nome, QStringLiteral("Pikachu Box"));
}
void TestRepositorioDecksSqlite::atualizar_substituiItens() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    auto d = deckPequeno("d1", "X");
    repo.criar(d);
    d.itens[0].quantidade = 2;
    repo.atualizar(d);
    auto lido = repo.buscar("d1");
    QVERIFY(lido.has_value());
    QCOMPARE(lido->itens[0].quantidade, 2);
}
void TestRepositorioDecksSqlite::deletar_remove_emCascata() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.criar(deckPequeno("d1", "X"));
    repo.deletar("d1");
    QVERIFY(!repo.buscar("d1").has_value());
    QSqlQuery q(m_db);
    q.exec("SELECT COUNT(*) FROM deck_cartas WHERE deck_id='d1'");
    QVERIFY(q.next()); QCOMPARE(q.value(0).toInt(), 0);
}
void TestRepositorioDecksSqlite::migrar_idempotente() {
    infraestrutura::RepositorioDecksSqlite repo(m_db);
    repo.migrar();
    repo.migrar();
    QVERIFY(true);
}

QTEST_APPLESS_MAIN(TestRepositorioDecksSqlite)
#include "test_repositorio_decks_sqlite.moc"
```

- [ ] **Step 2: Adicionar `Qt6::Sql` à função `adicionar_teste` em `tests/CMakeLists.txt` e registrar o teste**

Edit em `target_link_libraries` de `adicionar_teste`:

```cmake
function(adicionar_teste nome)
    set(arquivos ${ARGN})
    add_executable(${nome} ${arquivos})
    target_link_libraries(${nome} PRIVATE
        dominio
        infraestrutura
        servico
        Qt6::Core
        Qt6::Network
        Qt6::Sql
        Qt6::Test
    )
    target_include_directories(${nome} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${nome} COMMAND ${nome})
endfunction()
```

E acrescentar no fim do arquivo:

```cmake
adicionar_teste(test_repositorio_decks_sqlite test_repositorio_decks_sqlite.cpp)
```

- [ ] **Step 3: Ver RED**

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_repositorio_decks_sqlite -j$(nproc) 2>&1 | tail -8`
Expected: FAIL com `'repositorio_decks_sqlite.h' file not found`.

- [ ] **Step 4: GREEN — criar `src/infraestrutura/repositorios/repositorio_decks_sqlite.h`**

```cpp
#pragma once

#include "dominio/interfaces/i_repositorio_decks.h"

#include <QSqlDatabase>

namespace infraestrutura {

class RepositorioDecksSqlite : public dominio::IRepositorioDecks {
public:
    explicit RepositorioDecksSqlite(QSqlDatabase db);

    void                          migrar() override;
    void                          criar(const dominio::Deck& deck) override;
    void                          atualizar(const dominio::Deck& deck) override;
    void                          deletar(const QString& deck_id) override;
    std::optional<dominio::Deck>  buscar(const QString& deck_id) const override;
    QVector<dominio::Deck>        listar() const override;

private:
    QSqlDatabase m_db;
};

} // namespace infraestrutura
```

- [ ] **Step 5: GREEN — criar `src/infraestrutura/repositorios/repositorio_decks_sqlite.cpp`**

```cpp
#include "repositorio_decks_sqlite.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

namespace infraestrutura {

RepositorioDecksSqlite::RepositorioDecksSqlite(QSqlDatabase db) : m_db(std::move(db)) {}

void RepositorioDecksSqlite::migrar() {
    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON");
    q.exec("CREATE TABLE IF NOT EXISTS decks ("
           " id TEXT PRIMARY KEY, nome TEXT NOT NULL,"
           " criado_em INTEGER NOT NULL, atualizado_em INTEGER NOT NULL)");
    q.exec("CREATE TABLE IF NOT EXISTS deck_cartas ("
           " deck_id TEXT NOT NULL, carta_id_api TEXT NOT NULL,"
           " nome TEXT NOT NULL, set_ptcgo TEXT NOT NULL, numero TEXT NOT NULL,"
           " supertipo TEXT NOT NULL, subtipo_basic INTEGER NOT NULL DEFAULT 0,"
           " quantidade INTEGER NOT NULL,"
           " PRIMARY KEY (deck_id, carta_id_api),"
           " FOREIGN KEY (deck_id) REFERENCES decks(id) ON DELETE CASCADE)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_deck_cartas_deck ON deck_cartas(deck_id)");
}

namespace {
void inserirItens(QSqlDatabase& db, const dominio::Deck& deck) {
    QSqlQuery q(db);
    q.prepare("INSERT INTO deck_cartas (deck_id, carta_id_api, nome, set_ptcgo,"
              " numero, supertipo, subtipo_basic, quantidade) VALUES (?,?,?,?,?,?,?,?)");
    for (const auto& it : deck.itens) {
        q.bindValue(0, deck.id);
        q.bindValue(1, it.carta_id_api);
        q.bindValue(2, it.nome);
        q.bindValue(3, it.set_ptcgo);
        q.bindValue(4, it.numero);
        q.bindValue(5, it.supertipo);
        q.bindValue(6, it.subtipo_basic ? 1 : 0);
        q.bindValue(7, it.quantidade);
        q.exec();
    }
}
} // anon

void RepositorioDecksSqlite::criar(const dominio::Deck& deck) {
    m_db.transaction();
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO decks (id, nome, criado_em, atualizado_em) VALUES (?,?,?,?)");
    q.bindValue(0, deck.id);
    q.bindValue(1, deck.nome);
    q.bindValue(2, deck.criado_em);
    q.bindValue(3, deck.atualizado_em);
    q.exec();
    inserirItens(m_db, deck);
    m_db.commit();
}

void RepositorioDecksSqlite::atualizar(const dominio::Deck& deck) {
    m_db.transaction();
    QSqlQuery q(m_db);
    q.prepare("UPDATE decks SET nome=?, atualizado_em=? WHERE id=?");
    q.bindValue(0, deck.nome);
    q.bindValue(1, deck.atualizado_em);
    q.bindValue(2, deck.id);
    q.exec();

    q.prepare("DELETE FROM deck_cartas WHERE deck_id=?");
    q.bindValue(0, deck.id);
    q.exec();

    inserirItens(m_db, deck);
    m_db.commit();
}

void RepositorioDecksSqlite::deletar(const QString& deck_id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    q.exec();
}

std::optional<dominio::Deck> RepositorioDecksSqlite::buscar(const QString& deck_id) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT id, nome, criado_em, atualizado_em FROM decks WHERE id=?");
    q.bindValue(0, deck_id);
    if (!q.exec() || !q.next()) return std::nullopt;

    dominio::Deck d;
    d.id = q.value(0).toString();
    d.nome = q.value(1).toString();
    d.criado_em = q.value(2).toLongLong();
    d.atualizado_em = q.value(3).toLongLong();

    QSqlQuery qi(m_db);
    qi.prepare("SELECT carta_id_api, nome, set_ptcgo, numero, supertipo,"
               " subtipo_basic, quantidade FROM deck_cartas WHERE deck_id=?");
    qi.bindValue(0, deck_id);
    qi.exec();
    while (qi.next()) {
        dominio::DeckItem it;
        it.carta_id_api  = qi.value(0).toString();
        it.nome          = qi.value(1).toString();
        it.set_ptcgo     = qi.value(2).toString();
        it.numero        = qi.value(3).toString();
        it.supertipo     = qi.value(4).toString();
        it.subtipo_basic = qi.value(5).toInt() != 0;
        it.quantidade    = qi.value(6).toInt();
        d.itens.append(it);
    }
    return d;
}

QVector<dominio::Deck> RepositorioDecksSqlite::listar() const {
    QVector<dominio::Deck> out;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, nome, criado_em, atualizado_em FROM decks"
                " ORDER BY atualizado_em DESC"))
        return out;
    while (q.next()) {
        dominio::Deck d;
        d.id = q.value(0).toString();
        d.nome = q.value(1).toString();
        d.criado_em = q.value(2).toLongLong();
        d.atualizado_em = q.value(3).toLongLong();
        out.append(d);
    }
    return out;
}

} // namespace infraestrutura
```

- [ ] **Step 6: Atualizar `src/infraestrutura/CMakeLists.txt`** acrescentando `repositorios/repositorio_decks_sqlite.cpp`.

- [ ] **Step 7: GREEN — build e rodar**

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_repositorio_decks_sqlite -j$(nproc) && ./build_cxx23_strict/tests/test_repositorio_decks_sqlite`
Expected: `Totals: 4 passed, 0 failed`.

- [ ] **Step 8: Commit**

Mensagem: `feat(infra): F25 — RepositorioDecksSqlite com schema, CRUD e migração`

---

## Task 6: PopoverCarta widget

**Files:**
- Create: `src/apresentacao/widgets/popover_carta.h`
- Create: `src/apresentacao/widgets/popover_carta.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`

Widget reutilizável (sem teste isolado; cobertura prática vem do `AbaDeckbuilder`).

- [ ] **Step 1: Criar `popover_carta.h`**

```cpp
#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>

namespace apresentacao {

class PopoverCarta : public QWidget {
    Q_OBJECT
public:
    explicit PopoverCarta(dominio::IGerenciadorCache& cache, QWidget* parent = nullptr);

    void definirCarta(const dominio::CartaPokemon& carta,
                      int quantidade_no_deck, bool eh_basica);

signals:
    void adicionar(const dominio::CartaPokemon& carta);
    void remover(const dominio::CartaPokemon& carta);

private:
    dominio::IGerenciadorCache& m_cache;
    dominio::CartaPokemon       m_carta;
    QLabel*                     m_imagem{nullptr};
    QLabel*                     m_titulo{nullptr};
    QLabel*                     m_stats{nullptr};
    QPushButton*                m_btn_adicionar{nullptr};
    QPushButton*                m_btn_remover{nullptr};
};

} // namespace apresentacao
```

- [ ] **Step 2: Criar `popover_carta.cpp`**

```cpp
#include "popover_carta.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>

namespace apresentacao {

PopoverCarta::PopoverCarta(dominio::IGerenciadorCache& cache, QWidget* parent)
    : QWidget(parent), m_cache(cache)
{
    setMinimumWidth(220);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    m_imagem = new QLabel(this);
    m_imagem->setFixedSize(200, 280);
    m_imagem->setAlignment(Qt::AlignCenter);
    root->addWidget(m_imagem);

    m_titulo = new QLabel(this);
    m_titulo->setStyleSheet("font-weight:bold; font-size:13px");
    root->addWidget(m_titulo);

    m_stats = new QLabel(this);
    m_stats->setStyleSheet("color:#7F8C8D; font-size:11px");
    root->addWidget(m_stats);

    auto* botoes = new QHBoxLayout();
    m_btn_adicionar = new QPushButton("+ Adicionar", this);
    m_btn_adicionar->setObjectName("primary");
    m_btn_remover = new QPushButton("−", this);
    m_btn_remover->setObjectName("danger");
    m_btn_remover->setMaximumWidth(40);
    botoes->addWidget(m_btn_adicionar);
    botoes->addWidget(m_btn_remover);
    root->addLayout(botoes);

    connect(m_btn_adicionar, &QPushButton::clicked, this,
            [this]() { emit adicionar(m_carta); });
    connect(m_btn_remover, &QPushButton::clicked, this,
            [this]() { emit remover(m_carta); });
}

void PopoverCarta::definirCarta(const dominio::CartaPokemon& carta,
                                  int quantidade_no_deck, bool eh_basica)
{
    m_carta = carta;
    m_titulo->setText(QString("%1 · %2 %3")
        .arg(carta.nome, carta.colecao_ptcgo, carta.numero));
    m_stats->setText(QString("HP %1 · %2")
        .arg(carta.hp.isEmpty() ? "—" : carta.hp, carta.tipos.join("/")));

    if (eh_basica) {
        m_btn_adicionar->setEnabled(true);
        m_btn_adicionar->setText(QString("+ Adicionar (%1×)").arg(quantidade_no_deck));
    } else if (quantidade_no_deck >= 4) {
        m_btn_adicionar->setEnabled(false);
        m_btn_adicionar->setText("× máx (4/4)");
    } else {
        m_btn_adicionar->setEnabled(true);
        m_btn_adicionar->setText(QString("+ Adicionar (%1/4)").arg(quantidade_no_deck));
    }
    m_btn_remover->setEnabled(quantidade_no_deck > 0);

    const QString url = carta.url_imagem_grande.isEmpty()
        ? carta.url_imagem_pequena : carta.url_imagem_grande;
    if (url.isEmpty()) { m_imagem->setText("Sem imagem"); return; }
    if (auto dados = m_cache.recuperarImagem(url); dados.has_value()) {
        QPixmap px;
        if (px.loadFromData(*dados)) {
            m_imagem->setPixmap(px.scaled(200, 280, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
            return;
        }
    }
    m_imagem->setText("Carregando…");
}

} // namespace apresentacao
```

- [ ] **Step 3: Atualizar `src/apresentacao/CMakeLists.txt`** acrescentando `widgets/popover_carta.cpp`.

- [ ] **Step 4: Build app inteiro**

Run: `cmake --build build_cxx23_strict -j$(nproc) 2>&1 | tail -5`
Expected: build limpo.

- [ ] **Step 5: Commit**

Mensagem: `feat(ui): F25 — PopoverCarta com imagem, stats e botões + / −`

---

## Task 7: PainelListaDeck widget

**Files:**
- Create: `src/apresentacao/widgets/painel_lista_deck.h`
- Create: `src/apresentacao/widgets/painel_lista_deck.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`

Lista textual em monospace agrupada por Pokémon/Trainer/Energy.

- [ ] **Step 1: Criar `painel_lista_deck.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"

#include <QWidget>
#include <QListWidget>

namespace apresentacao {

class PainelListaDeck : public QWidget {
    Q_OBJECT
public:
    explicit PainelListaDeck(QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck);

signals:
    void cartaSelecionada(const QString& carta_id_api);

private:
    QListWidget* m_lista{nullptr};
};

} // namespace apresentacao
```

- [ ] **Step 2: Criar `painel_lista_deck.cpp`**

```cpp
#include "painel_lista_deck.h"

#include <QVBoxLayout>
#include <QListWidgetItem>
#include <QFont>
#include <QColor>

namespace apresentacao {

PainelListaDeck::PainelListaDeck(QWidget* parent) : QWidget(parent) {
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    m_lista = new QListWidget(this);
    QFont f("Monospace");
    f.setStyleHint(QFont::TypeWriter);
    m_lista->setFont(f);
    l->addWidget(m_lista);

    connect(m_lista, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty()) emit cartaSelecionada(id);
    });
}

void PainelListaDeck::atualizar(const dominio::Deck& deck) {
    m_lista->clear();

    auto adicionarSecao = [this](const QString& rotulo, int total) {
        auto* h = new QListWidgetItem(QString("%1: %2").arg(rotulo).arg(total));
        h->setFlags(Qt::NoItemFlags);
        h->setForeground(QColor("#7F8C8D"));
        m_lista->addItem(h);
    };

    QVector<dominio::DeckItem> p, t, e;
    int totP = 0, totT = 0, totE = 0;
    for (const auto& it : deck.itens) {
        if (it.supertipo == "Pokémon") { p << it; totP += it.quantidade; }
        else if (it.supertipo == "Trainer") { t << it; totT += it.quantidade; }
        else { e << it; totE += it.quantidade; }
    }

    auto despejar = [this](const QVector<dominio::DeckItem>& v) {
        for (const auto& it : v) {
            const QString linha = QString("%1 %2 %3 %4")
                .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
            auto* w = new QListWidgetItem(linha);
            w->setData(Qt::UserRole, it.carta_id_api);
            m_lista->addItem(w);
        }
    };

    if (!p.isEmpty()) { adicionarSecao("Pokémon", totP); despejar(p); }
    if (!t.isEmpty()) { adicionarSecao("Trainer", totT); despejar(t); }
    if (!e.isEmpty()) { adicionarSecao("Energy",  totE); despejar(e); }
}

} // namespace apresentacao
```

- [ ] **Step 3: Atualizar `src/apresentacao/CMakeLists.txt`** acrescentando `widgets/painel_lista_deck.cpp`.

- [ ] **Step 4: Build**

Run: `cmake --build build_cxx23_strict -j$(nproc) 2>&1 | tail -5`
Expected: build limpo.

- [ ] **Step 5: Commit**

Mensagem: `feat(ui): F25 — PainelListaDeck monospace agrupado por categoria`

---

## Task 8: StripCartasDeck widget

**Files:**
- Create: `src/apresentacao/widgets/strip_cartas_deck.h`
- Create: `src/apresentacao/widgets/strip_cartas_deck.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`

Faixa horizontal scrollável de imagens com badge de quantidade. Implementa um sub-widget `MiniCarta` no anonymous namespace do `.cpp`.

- [ ] **Step 1: Criar `strip_cartas_deck.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_cliente_http.h"

#include <QWidget>
#include <QScrollArea>
#include <QHBoxLayout>

namespace apresentacao {

class StripCartasDeck : public QWidget {
    Q_OBJECT
public:
    explicit StripCartasDeck(dominio::IClienteHttp& cliente,
                              dominio::IGerenciadorCache& cache,
                              QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck);

signals:
    void cartaClicada(const QString& carta_id_api);

private:
    dominio::IClienteHttp&      m_cliente;
    dominio::IGerenciadorCache& m_cache;
    QScrollArea*                m_scroll{nullptr};
    QWidget*                    m_container{nullptr};
    QHBoxLayout*                m_linha{nullptr};

    void limpar();
};

} // namespace apresentacao
```

- [ ] **Step 2: Criar `strip_cartas_deck.cpp`**

```cpp
#include "strip_cartas_deck.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QMouseEvent>

namespace apresentacao {

namespace {

class MiniCarta : public QWidget {
    Q_OBJECT
public:
    MiniCarta(const QString& id, int qtd, QWidget* parent = nullptr)
        : QWidget(parent), m_id(id) {
        setFixedSize(60, 90);
        m_imagem = new QLabel(this);
        m_imagem->setGeometry(0, 0, 60, 84);
        m_imagem->setAlignment(Qt::AlignCenter);
        m_imagem->setStyleSheet("background:#ddd; border-radius:3px;");
        m_badge = new QLabel(QString::number(qtd), this);
        m_badge->setGeometry(40, -2, 22, 22);
        m_badge->setAlignment(Qt::AlignCenter);
        m_badge->setStyleSheet(
            "background:#3DAEE9; color:white; border-radius:11px;"
            " font-weight:bold; font-size:11px;");
    }
    void definirImagem(const QPixmap& px) {
        if (!px.isNull())
            m_imagem->setPixmap(px.scaled(60, 84, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
    }
    QString id() const { return m_id; }

signals:
    void clicada(const QString& id);

protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) emit clicada(m_id);
    }

private:
    QString m_id;
    QLabel* m_imagem{nullptr};
    QLabel* m_badge{nullptr};
};

} // anon

StripCartasDeck::StripCartasDeck(dominio::IClienteHttp& cliente,
                                   dominio::IGerenciadorCache& cache,
                                   QWidget* parent)
    : QWidget(parent), m_cliente(cliente), m_cache(cache)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    m_scroll = new QScrollArea(this);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFixedHeight(110);

    m_container = new QWidget(m_scroll);
    m_linha = new QHBoxLayout(m_container);
    m_linha->setContentsMargins(4, 4, 4, 4);
    m_linha->setSpacing(6);
    m_linha->addStretch();
    m_scroll->setWidget(m_container);
    root->addWidget(m_scroll);
}

void StripCartasDeck::limpar() {
    while (auto* item = m_linha->takeAt(0)) {
        if (auto* w = item->widget()) w->deleteLater();
        delete item;
    }
    m_linha->addStretch();
}

void StripCartasDeck::atualizar(const dominio::Deck& deck) {
    limpar();
    for (const auto& it : deck.itens) {
        auto* mini = new MiniCarta(it.carta_id_api, it.quantidade, m_container);
        connect(mini, &MiniCarta::clicada, this, &StripCartasDeck::cartaClicada);
        m_linha->insertWidget(m_linha->count() - 1, mini);

        const QString possivel_url = QString(
            "https://images.pokemontcg.io/%1/%2.png"
        ).arg(it.set_ptcgo.toLower(), it.numero);

        if (auto dados = m_cache.recuperarImagem(possivel_url); dados.has_value()) {
            QPixmap px; px.loadFromData(*dados);
            mini->definirImagem(px);
        }
    }
}

} // namespace apresentacao

#include "strip_cartas_deck.moc"
```

- [ ] **Step 3: Atualizar `src/apresentacao/CMakeLists.txt`** acrescentando `widgets/strip_cartas_deck.cpp`.

- [ ] **Step 4: Build**

Run: `cmake --build build_cxx23_strict -j$(nproc) 2>&1 | tail -5`
Expected: build limpo.

- [ ] **Step 5: Commit**

Mensagem: `feat(ui): F25 — StripCartasDeck horizontal com badge de quantidade`

---

## Task 9: AbaDeckbuilder com TDD (3 testes)

**Files:**
- Create: `tests/test_aba_deckbuilder.cpp`
- Modify: `tests/CMakeLists.txt`
- Create: `src/apresentacao/widgets/aba_deckbuilder.h`
- Create: `src/apresentacao/widgets/aba_deckbuilder.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`

- [ ] **Step 1: RED — escrever `tests/test_aba_deckbuilder.cpp`**

```cpp
#include "apresentacao/widgets/aba_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QTest>
#include <QObject>

namespace {

class RepositorioDecksFake : public dominio::IRepositorioDecks {
public:
    int qtdAtualizar = 0;
    void migrar() override {}
    void criar(const dominio::Deck&) override {}
    void atualizar(const dominio::Deck&) override { ++qtdAtualizar; }
    void deletar(const QString&) override {}
    std::optional<dominio::Deck> buscar(const QString& id) const override {
        if (id == "d1") {
            dominio::Deck d; d.id = "d1"; d.nome = "Teste"; return d;
        }
        return std::nullopt;
    }
    QVector<dominio::Deck> listar() const override { return {}; }
};

class ServicoFake : public dominio::IServicoDeckbuilder {
public:
    int qtdTentarAdicionar = 0;
    QString ultimaCartaAdicionada;
    dominio::ResultadoAdicao tentarAdicionar(dominio::Deck& d, const dominio::CartaPokemon& c) override {
        ++qtdTentarAdicionar;
        ultimaCartaAdicionada = c.id;
        dominio::DeckItem it;
        it.carta_id_api = c.id; it.nome = c.nome; it.quantidade = 1;
        it.supertipo = c.supertipo;
        d.itens.append(it);
        return dominio::ResultadoAdicao::Ok;
    }
    void remover(dominio::Deck&, const QString&) override {}
    dominio::EstadoValidacao validar(const dominio::Deck& d) const override {
        dominio::EstadoValidacao e;
        for (const auto& it : d.itens) e.total += it.quantidade;
        e.completo = e.total == 60; e.valido = e.completo;
        return e;
    }
};

class CacheFake : public dominio::IGerenciadorCache {
public:
    bool salvarCarta(const dominio::CartaPokemon&) override { return true; }
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString&) const override { return std::nullopt; }
    bool salvarImagem(const QString&, const QByteArray&) override { return true; }
    std::optional<QByteArray> recuperarImagem(const QString&) const override { return std::nullopt; }
};

class ClienteFake : public dominio::IClienteHttp {
public:
    void get(const QString&, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)>) override {}
    void cancelarPendentes() override {}
};

class RepositorioCartasFake : public dominio::IRepositorioCartas {
public:
    void buscarCartas(const QString&, int, int,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void buscarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}
    bool disponivel() const override { return true; }
};

} // anon

class TestAbaDeckbuilder : public QObject {
    Q_OBJECT
private slots:
    void carregaDeckPorId();
    void cliqueAdicionarChamaServico();
    void editarNomeDisparaAutoSaveDebounce500ms();
};

void TestAbaDeckbuilder::carregaDeckPorId() {
    auto repo = std::make_shared<RepositorioDecksFake>();
    auto serv = std::make_shared<ServicoFake>();
    auto repC = std::make_shared<RepositorioCartasFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, cli, cache);
    QCOMPARE(aba.nomeDeck(), QStringLiteral("Teste"));
}

void TestAbaDeckbuilder::cliqueAdicionarChamaServico() {
    auto repo = std::make_shared<RepositorioDecksFake>();
    auto serv = std::make_shared<ServicoFake>();
    auto repC = std::make_shared<RepositorioCartasFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, cli, cache);

    dominio::CartaPokemon c; c.id = "pal-191"; c.nome = "Pikachu ex"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(c);

    QCOMPARE(serv->qtdTentarAdicionar, 1);
    QCOMPARE(serv->ultimaCartaAdicionada, QStringLiteral("pal-191"));
}

void TestAbaDeckbuilder::editarNomeDisparaAutoSaveDebounce500ms() {
    auto repo = std::make_shared<RepositorioDecksFake>();
    auto serv = std::make_shared<ServicoFake>();
    auto repC = std::make_shared<RepositorioCartasFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, cli, cache);

    aba.simularEditarNome("Pikachu Box A");
    aba.simularEditarNome("Pikachu Box AB");
    aba.simularEditarNome("Pikachu Box ABC");
    QCOMPARE(repo->qtdAtualizar, 0);

    QTest::qWait(700);
    QCOMPARE(repo->qtdAtualizar, 1);
}

QTEST_MAIN(TestAbaDeckbuilder)
#include "test_aba_deckbuilder.moc"
```

- [ ] **Step 2: Registrar no CMake e ver RED**

```cmake
adicionar_teste_widget(test_aba_deckbuilder test_aba_deckbuilder.cpp)
```

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_aba_deckbuilder -j$(nproc) 2>&1 | tail -8`
Expected: FAIL com `aba_deckbuilder.h` not found.

- [ ] **Step 3: GREEN — criar `src/apresentacao/widgets/aba_deckbuilder.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <memory>

namespace apresentacao {

class GridCartas;
class PainelListaDeck;
class StripCartasDeck;
class PopoverCarta;

class AbaDeckbuilder : public QWidget {
    Q_OBJECT
public:
    explicit AbaDeckbuilder(
        const QString& deck_id,
        std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
        std::shared_ptr<dominio::IServicoDeckbuilder> servico,
        std::shared_ptr<dominio::IRepositorioCartas> repo_cartas,
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
        QWidget* parent = nullptr
    );

    QString nomeDeck() const;

    // Pontos de teste expostos: simulam interação do usuário sem rede.
    void simularAdicionarCarta(const dominio::CartaPokemon& carta);
    void simularEditarNome(const QString& novo);

private:
    void configurarLayout();
    void rerenderizar();
    void agendarSave();
    void salvar();

    QString                                       m_deck_id;
    std::shared_ptr<dominio::IRepositorioDecks>   m_repo_decks;
    std::shared_ptr<dominio::IServicoDeckbuilder> m_servico;
    std::shared_ptr<dominio::IRepositorioCartas>  m_repo_cartas;
    dominio::IClienteHttp&                        m_cliente;
    dominio::IGerenciadorCache&                   m_cache;

    dominio::Deck    m_deck;
    QLineEdit*       m_campo_nome{nullptr};
    QLabel*          m_lbl_validade{nullptr};
    QPushButton*     m_btn_exportar{nullptr};
    GridCartas*      m_grid_busca{nullptr};
    PainelListaDeck* m_painel_lista{nullptr};
    StripCartasDeck* m_strip{nullptr};
    PopoverCarta*    m_popover{nullptr};
    QTimer*          m_timer_save{nullptr};
};

} // namespace apresentacao
```

- [ ] **Step 4: GREEN — criar `src/apresentacao/widgets/aba_deckbuilder.cpp`**

```cpp
#include "aba_deckbuilder.h"
#include "grid_cartas.h"
#include "painel_lista_deck.h"
#include "strip_cartas_deck.h"
#include "popover_carta.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDateTime>
#include <QCursor>

namespace apresentacao {

AbaDeckbuilder::AbaDeckbuilder(
    const QString& deck_id,
    std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
    std::shared_ptr<dominio::IServicoDeckbuilder> servico,
    std::shared_ptr<dominio::IRepositorioCartas> repo_cartas,
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent)
    , m_deck_id(deck_id)
    , m_repo_decks(std::move(repo_decks))
    , m_servico(std::move(servico))
    , m_repo_cartas(std::move(repo_cartas))
    , m_cliente(cliente)
    , m_cache(cache)
{
    if (auto d = m_repo_decks->buscar(m_deck_id); d.has_value()) m_deck = *d;
    else { m_deck.id = m_deck_id; m_deck.nome = "Deck novo";
           m_deck.criado_em = m_deck.atualizado_em = QDateTime::currentMSecsSinceEpoch(); }

    m_timer_save = new QTimer(this);
    m_timer_save->setSingleShot(true);
    m_timer_save->setInterval(500);
    connect(m_timer_save, &QTimer::timeout, this, &AbaDeckbuilder::salvar);

    configurarLayout();
    rerenderizar();
}

QString AbaDeckbuilder::nomeDeck() const { return m_deck.nome; }

void AbaDeckbuilder::configurarLayout() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* header = new QHBoxLayout();
    m_campo_nome = new QLineEdit(m_deck.nome, this);
    m_campo_nome->setObjectName("campoNomeDeck");
    m_campo_nome->setStyleSheet("font-weight:bold; font-size:14px");
    connect(m_campo_nome, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_deck.nome = t;
        agendarSave();
    });
    m_lbl_validade = new QLabel(this);
    m_lbl_validade->setObjectName("labelValidade");
    m_btn_exportar = new QPushButton("Exportar", this);
    m_btn_exportar->setObjectName("primary");
    header->addWidget(m_campo_nome);
    header->addWidget(m_lbl_validade);
    header->addStretch();
    header->addWidget(m_btn_exportar);
    root->addLayout(header);

    auto* corpo = new QHBoxLayout();
    m_grid_busca = new GridCartas(m_cliente, m_cache, this);
    corpo->addWidget(m_grid_busca, 1);

    auto* deckCol = new QVBoxLayout();
    m_painel_lista = new PainelListaDeck(this);
    m_strip = new StripCartasDeck(m_cliente, m_cache, this);
    deckCol->addWidget(m_painel_lista, 1);
    deckCol->addWidget(m_strip, 0);
    corpo->addLayout(deckCol, 1);
    root->addLayout(corpo);

    m_popover = new PopoverCarta(m_cache, this);
    m_popover->setWindowFlags(Qt::Popup);
    m_popover->hide();
    connect(m_popover, &PopoverCarta::adicionar, this, [this](const dominio::CartaPokemon& c) {
        simularAdicionarCarta(c);
        m_popover->hide();
    });
    connect(m_popover, &PopoverCarta::remover, this, [this](const dominio::CartaPokemon& c) {
        m_servico->remover(m_deck, c.id);
        rerenderizar();
        agendarSave();
        m_popover->hide();
    });

    connect(m_grid_busca, &GridCartas::cartaClicada, this,
            [this](const dominio::CartaPokemon& c) {
        int qtd = 0;
        bool basica = (c.supertipo == "Energy" && c.subtipos.contains("Basic"));
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == c.id) qtd = it.quantidade;
        m_popover->definirCarta(c, qtd, basica);
        m_popover->move(QCursor::pos());
        m_popover->show();
    });
}

void AbaDeckbuilder::rerenderizar() {
    m_painel_lista->atualizar(m_deck);
    m_strip->atualizar(m_deck);
    const auto e = m_servico->validar(m_deck);
    QString cor = "#27AE60";
    if (!e.items_acima_limite.isEmpty()) cor = "#DA4453";
    else if (!e.completo) cor = "#F39C12";
    m_lbl_validade->setText(QString("<b style='color:%1'>%2/60 %3</b>")
        .arg(cor).arg(e.total).arg(e.valido ? "✓" : "⚠"));
}

void AbaDeckbuilder::simularAdicionarCarta(const dominio::CartaPokemon& carta) {
    if (m_servico->tentarAdicionar(m_deck, carta) == dominio::ResultadoAdicao::Ok) {
        rerenderizar();
        agendarSave();
    }
}

void AbaDeckbuilder::simularEditarNome(const QString& novo) {
    m_campo_nome->setText(novo);
}

void AbaDeckbuilder::agendarSave() {
    m_deck.atualizado_em = QDateTime::currentMSecsSinceEpoch();
    m_timer_save->start();
}

void AbaDeckbuilder::salvar() {
    m_repo_decks->atualizar(m_deck);
}

} // namespace apresentacao
```

- [ ] **Step 5: Atualizar `src/apresentacao/CMakeLists.txt`** acrescentando `widgets/aba_deckbuilder.cpp`.

- [ ] **Step 6: GREEN — build e rodar**

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_aba_deckbuilder -j$(nproc) && ./build_cxx23_strict/tests/test_aba_deckbuilder`
Expected: `Totals: 3 passed, 0 failed`.

- [ ] **Step 7: Commit**

Mensagem: `feat(ui): F25 — AbaDeckbuilder com auto-save debounced e popover central`

---

## Task 10: AbaDecks (hub) com TDD mínimo

**Files:**
- Create: `tests/test_aba_decks.cpp`
- Modify: `tests/CMakeLists.txt`
- Create: `src/apresentacao/widgets/aba_decks.h`
- Create: `src/apresentacao/widgets/aba_decks.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`

- [ ] **Step 1: RED — escrever `tests/test_aba_decks.cpp`**

```cpp
#include "apresentacao/widgets/aba_decks.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"

#include <QTest>
#include <QObject>
#include <memory>

namespace {

class RepoFake : public dominio::IRepositorioDecks {
public:
    QVector<dominio::Deck> store;
    void migrar() override {}
    void criar(const dominio::Deck& d) override { store.append(d); }
    void atualizar(const dominio::Deck&) override {}
    void deletar(const QString& id) override {
        for (int i = 0; i < store.size(); ++i)
            if (store[i].id == id) { store.removeAt(i); return; }
    }
    std::optional<dominio::Deck> buscar(const QString& id) const override {
        for (const auto& d : store) if (d.id == id) return d;
        return std::nullopt;
    }
    QVector<dominio::Deck> listar() const override { return store; }
};

class SerFake : public dominio::ISerializadorPtcgl {
public:
    QString emitir(const dominio::Deck&) const override { return ""; }
    dominio::ResultadoParsePtcgl parsear(const QString&) const override {
        dominio::Deck d; d.id = "novo"; d.nome = "Importado"; return d;
    }
};

} // anon

class TestAbaDecks : public QObject {
    Q_OBJECT
private slots:
    void clicarNovoDeck_chamaCriarERefresh();
};

void TestAbaDecks::clicarNovoDeck_chamaCriarERefresh() {
    auto repo = std::make_shared<RepoFake>();
    auto ser  = std::make_shared<SerFake>();
    apresentacao::AbaDecks aba(repo, ser);

    aba.simularNovoDeck();
    QCOMPARE(repo->store.size(), 1);
    QVERIFY(!repo->store[0].id.isEmpty());
}

QTEST_MAIN(TestAbaDecks)
#include "test_aba_decks.moc"
```

- [ ] **Step 2: Registrar no CMake e ver RED**

```cmake
adicionar_teste_widget(test_aba_decks test_aba_decks.cpp)
```

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_aba_decks -j$(nproc) 2>&1 | tail -8`
Expected: FAIL com `aba_decks.h` not found.

- [ ] **Step 3: GREEN — criar `src/apresentacao/widgets/aba_decks.h`**

```cpp
#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <memory>

namespace apresentacao {

class AbaDecks : public QWidget {
    Q_OBJECT
public:
    explicit AbaDecks(
        std::shared_ptr<dominio::IRepositorioDecks> repo,
        std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
        QWidget* parent = nullptr
    );

    void simularNovoDeck();

signals:
    void abrirDeck(const QString& deck_id);

private:
    void recarregar();
    void importarTexto();

    std::shared_ptr<dominio::IRepositorioDecks>   m_repo;
    std::shared_ptr<dominio::ISerializadorPtcgl>  m_serializador;
    QListWidget* m_lista{nullptr};
    QPushButton* m_btn_novo{nullptr};
    QPushButton* m_btn_importar{nullptr};
};

} // namespace apresentacao
```

- [ ] **Step 4: GREEN — criar `src/apresentacao/widgets/aba_decks.cpp`**

```cpp
#include "aba_decks.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidgetItem>
#include <QInputDialog>
#include <QMessageBox>
#include <QUuid>
#include <QDateTime>

namespace apresentacao {

AbaDecks::AbaDecks(
    std::shared_ptr<dominio::IRepositorioDecks> repo,
    std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
    QWidget* parent)
    : QWidget(parent), m_repo(std::move(repo)), m_serializador(std::move(serializador))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* topo = new QHBoxLayout();
    m_btn_novo = new QPushButton("+ Novo deck", this);
    m_btn_novo->setObjectName("primary");
    m_btn_importar = new QPushButton("Importar texto", this);
    topo->addWidget(m_btn_novo);
    topo->addWidget(m_btn_importar);
    topo->addStretch();
    root->addLayout(topo);

    m_lista = new QListWidget(this);
    root->addWidget(m_lista);

    connect(m_btn_novo, &QPushButton::clicked, this, &AbaDecks::simularNovoDeck);
    connect(m_btn_importar, &QPushButton::clicked, this, &AbaDecks::importarTexto);
    connect(m_lista, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) {
        emit abrirDeck(it->data(Qt::UserRole).toString());
    });

    recarregar();
}

void AbaDecks::recarregar() {
    m_lista->clear();
    for (const auto& d : m_repo->listar()) {
        auto* it = new QListWidgetItem(QString("%1   (%2 cartas)").arg(d.nome).arg(d.itens.size()));
        it->setData(Qt::UserRole, d.id);
        m_lista->addItem(it);
    }
}

void AbaDecks::simularNovoDeck() {
    dominio::Deck d;
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.nome          = "Deck novo";
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    m_repo->criar(d);
    recarregar();
    emit abrirDeck(d.id);
}

void AbaDecks::importarTexto() {
    bool ok = false;
    const QString texto = QInputDialog::getMultiLineText(
        this, "Importar deck PTCGL", "Cole a lista de cartas:", "", &ok);
    if (!ok || texto.isEmpty()) return;

    const auto r = m_serializador->parsear(texto);
    if (auto* erro = std::get_if<dominio::ErroParsePtcgl>(&r)) {
        QMessageBox::warning(this, "Erro de import",
            QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
        return;
    }
    auto d = std::get<dominio::Deck>(r);
    d.id            = QUuid::createUuid().toString(QUuid::WithoutBraces);
    d.criado_em     = QDateTime::currentMSecsSinceEpoch();
    d.atualizado_em = d.criado_em;
    m_repo->criar(d);
    recarregar();
    emit abrirDeck(d.id);
}

} // namespace apresentacao
```

- [ ] **Step 5: Atualizar `src/apresentacao/CMakeLists.txt`** acrescentando `widgets/aba_decks.cpp`.

- [ ] **Step 6: GREEN — build e rodar**

Run: `cmake -B build_cxx23_strict -S . && cmake --build build_cxx23_strict --target test_aba_decks -j$(nproc) && ./build_cxx23_strict/tests/test_aba_decks`
Expected: `Totals: 1 passed, 0 failed`.

- [ ] **Step 7: Commit**

Mensagem: `feat(ui): F25 — AbaDecks hub com lista, novo deck e importar PTCGL`

---

## Task 11: Integração com JanelaPrincipal + auto-migração

**Files:**
- Modify: `src/apresentacao/janelas/janela_principal.h`
- Modify: `src/apresentacao/janelas/janela_principal.cpp`
- Modify: `TODO.md`

Membros existentes da `JanelaPrincipal` (já confirmados):
- `m_banco` (`std::unique_ptr<infraestrutura::GerenciadorBancoDados>`) — método `banco()` retorna `QSqlDatabase`.
- `m_cache` (`std::unique_ptr<infraestrutura::GerenciadorCacheCartas>`).
- `m_cliente_http` (raw `infraestrutura::ClienteHttp*`).
- `m_servico_cartas` (`std::shared_ptr<servico::ServicoConsultaCartas>`).
- `m_tab_widget` (NÃO `m_tabs`).
- Métodos `configurarServicos()` e `configurarUI()`.
- `RepositorioCartasScrydex` é hoje variável local em `configurarServicos()` (linha 56) — vamos promovê-la a membro `m_repositorio_cartas` para reaproveitar no AbaDeckbuilder.

- [ ] **Step 1: Adicionar campos e includes em `janela_principal.h`**

Acrescentar nos includes:

```cpp
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
```

Forward declarations dentro de `namespace apresentacao`:

```cpp
class AbaDecks;
class AbaDeckbuilder;
```

Membros novos na seção privada (depois dos existentes):

```cpp
    std::shared_ptr<dominio::IRepositorioCartas>   m_repositorio_cartas;
    std::shared_ptr<dominio::IRepositorioDecks>    m_repo_decks;
    std::shared_ptr<dominio::IServicoDeckbuilder>  m_servico_deckbuilder;
    std::shared_ptr<dominio::ISerializadorPtcgl>   m_serializador_ptcgl;
    apresentacao::AbaDecks*                        m_aba_decks{nullptr};
```

- [ ] **Step 2: Atualizar `janela_principal.cpp::configurarServicos()`**

Acrescentar includes no topo do `.cpp`:

```cpp
#include "infraestrutura/repositorios/repositorio_decks_sqlite.h"
#include "servico/servico_deckbuilder.h"
#include "servico/serializador_ptcgl.h"
#include "apresentacao/widgets/aba_decks.h"
#include "apresentacao/widgets/aba_deckbuilder.h"
```

Substituir o `auto scrydex = ...` da linha 56 por uso do membro:

```cpp
// antes:
// auto scrydex = std::make_shared<infraestrutura::RepositorioCartasScrydex>(
//     *m_cliente_http, *m_cache);
// m_servico_cartas = std::make_shared<servico::ServicoConsultaCartas>(scrydex);

// depois:
m_repositorio_cartas = std::make_shared<infraestrutura::RepositorioCartasScrydex>(
    *m_cliente_http, *m_cache);
m_servico_cartas = std::make_shared<servico::ServicoConsultaCartas>(m_repositorio_cartas);
```

Acrescentar (após o bloco de Limitless) a inicialização do Deckbuilder:

```cpp
m_repo_decks = std::make_shared<infraestrutura::RepositorioDecksSqlite>(m_banco->banco());
m_repo_decks->migrar();
m_servico_deckbuilder = std::make_shared<servico::ServicoDeckbuilder>();
m_serializador_ptcgl  = std::make_shared<servico::SerializadorPtcgl>();
```

- [ ] **Step 3: Adicionar a aba "Decks" e wire do `abrirDeck` em `configurarUI()`**

Após a criação das abas existentes (próximo aos outros `m_tab_widget->addTab(...)`):

```cpp
m_aba_decks = new apresentacao::AbaDecks(m_repo_decks, m_serializador_ptcgl, this);
m_tab_widget->addTab(m_aba_decks, "Decks");

connect(m_aba_decks, &apresentacao::AbaDecks::abrirDeck, this,
        [this](const QString& deck_id) {
    auto* aba = new apresentacao::AbaDeckbuilder(
        deck_id, m_repo_decks, m_servico_deckbuilder, m_repositorio_cartas,
        *m_cliente_http, *m_cache);
    const int idx = m_tab_widget->addTab(aba, "Deck");
    m_tab_widget->setTabsClosable(true);
    m_tab_widget->setCurrentIndex(idx);
});
```

- [ ] **Step 4: Build app inteiro**

Run: `cmake --build build_cxx23_strict -j$(nproc) 2>&1 | tail -8`
Expected: `[100%] Built target PokemonTCGViewer`. Se houver erro de nome, ajustar com base nos membros reais da `JanelaPrincipal`.

- [ ] **Step 5: Smoke test manual**

Run: `./build_cxx23_strict/src/main/PokemonTCGViewer`

Esperado:
- Aba "Decks" aparece na barra de abas.
- "+ Novo deck" cria deck e abre uma aba "Deck" do editor.
- Editor mostra header com nome editável + validade `0/60 ⚠` em amarelo.
- Pesquisar carta → clicar → popover com `+ Adicionar`.
- Adicionar incrementa quantidade e o strip atualiza com badge.
- Editar nome e aguardar 500 ms persiste no SQLite.
- Reabrir o app: deck e itens permanecem.

- [ ] **Step 6: Rodar todo o ctest**

Run: `cd build_cxx23_strict && ctest --output-on-failure 2>&1 | tail -15`
Expected: `100% tests passed`. Total = 4 testes pré-F25 + 5 novos = 9 testes.

- [ ] **Step 7: Atualizar `TODO.md`**

Marcar F25 como concluído na linha correspondente:

```markdown
| F25 | FUNC | Deckbuilder ... | Alta | F6, F8 | Alta | ✅ Concluído | ✓ |
```

- [ ] **Step 8: Commit final + push**

Comandos:
```
git add src/apresentacao/janelas/janela_principal.h src/apresentacao/janelas/janela_principal.cpp TODO.md
git commit -m "feat(app): F25 — integração do Deckbuilder na janela principal + auto-migração"
git push origin main
```

---

## Encerramento

Após todas as 11 tasks concluídas:

- F25 ✅ na TODO.md.
- 5 novos testes (test_validacao_deck, test_serializador_ptcgl, test_repositorio_decks_sqlite, test_aba_deckbuilder, test_aba_decks) passando — somando 9 testes no ctest.
- Build limpo sob `-Werror` e `STRICT_BUILD=ON`.
- Próximas features (F26 Decklist PDF, F25.1 Reserva, F25.2 Limitless import) podem reaproveitar `IRepositorioDecks`, `ISerializadorPtcgl` e `AbaDeckbuilder` sem refatoração.
