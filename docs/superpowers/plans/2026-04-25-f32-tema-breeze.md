# F32 — Tema Breeze embutido — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Substituir o QSS hoje montado em strings C++ por um template Breeze embutido em `:/temas/breeze.qss.in` carregado em runtime, com SVGs do Breeze para indicators, persistência da escolha em `QSettings`, sincronização entre o `themeBtn` do header e um novo grupo "Aparência" no `DialogoConfiguracoes`, deixando o código preparado para F31 (i18n) e F32.1 (animações).

**Architecture:** API pública de `tema::*` mantida idêntica; toda a mudança está encapsulada em `tema.cpp`. QSS vira template com placeholders `@TOKEN@` substituídos em runtime pelos getters existentes. Singleton `tema::Notificador` (QObject) emite `modoMudou(ModoTema)` em cada `definirModo`, com idempotência para evitar loops. `Fusion` continua sendo o `QStyle` base.

**Tech Stack:** C++23, Qt 6.10.2, QtTest, CMake 3.16+, QResource, QSettings.

**Spec de referência:** `docs/superpowers/specs/2026-04-25-f32-tema-breeze-design.md`

---

## File Structure

### Novos arquivos

| Arquivo | Responsabilidade |
|---|---|
| `resources/temas/breeze.qss.in` | Template QSS único com placeholders `@TOKEN@` |
| `resources/temas/svgs/radio-on.svg` | Indicator de QRadioButton selecionado |
| `resources/temas/svgs/radio-off.svg` | Indicator de QRadioButton não-selecionado |
| `resources/temas/svgs/check-on.svg` | Indicator de QCheckBox marcado |
| `resources/temas/svgs/check-off.svg` | Indicator de QCheckBox não-marcado |
| `resources/temas/svgs/arrow-down.svg` | Seta para QComboBox::down-arrow e QSpinBox::down-arrow |
| `resources/temas/svgs/arrow-up.svg` | Seta para QSpinBox::up-arrow |
| `resources/temas/svgs/close.svg` | Botão de fechar de QTabBar |
| `src/apresentacao/tema/notificador.h` | Singleton QObject com sinal `modoMudou(ModoTema)` |
| `src/apresentacao/tema/notificador.cpp` | Implementação do singleton |
| `src/apresentacao/configuracoes/chaves_settings.h` | Chaves centralizadas de `QSettings` (A4) |
| `src/apresentacao/animacoes/.gitkeep` | Reserva de diretório para F32.1 (B3) |
| `LICENSES/breeze-icons-LGPL-3.0.txt` | Texto LGPL-3 + créditos a KDE/breeze-icons |
| `tests/test_tema.cpp` | Suíte unitária para tokens, notificador, persistência, template |
| `tests/test_dialogo_configuracoes_aparencia.cpp` | Testes do novo grupo Aparência |

### Arquivos modificados

| Arquivo | Mudança |
|---|---|
| `resources/recursos.qrc` | + prefixo `/temas` com template e SVGs |
| `src/apresentacao/tema/tema.h` | + tokens `hover()`, `alternada()`, `focusHalo()`; + overloads `QColor`; + `notificador()` |
| `src/apresentacao/tema/tema.cpp` | -150 linhas QSS inline; +`carregarTemplate`; +`substituirTokens`; +leitura/escrita `QSettings`; +emit `modoMudou`; +comentário B5 |
| `src/apresentacao/CMakeLists.txt` | +`tema/notificador.cpp` |
| `src/apresentacao/dialogos/dialogo_configuracoes.h` | +membros para grupo Aparência; +`retranslateUi()`; +`changeEvent()` |
| `src/apresentacao/dialogos/dialogo_configuracoes.cpp` | +grupo "Aparência" com 3 radios; estrutura `configurarLayout`+`retranslateUi` (A2) |
| `src/apresentacao/janelas/janela_principal.cpp` | Conectar `notificador().modoMudou` ao `atualizarBotaoTema` para sincronização |
| `tests/CMakeLists.txt` | +2 testes novos via `adicionar_teste_widget` |
| `tests/test_tema_qss.cpp` | Mantido — continua validando ausência de warnings e hover/pressed (rede de segurança) |
| `README.md` | +bloco "Créditos" mencionando KDE/breeze-icons LGPL-3 |
| `TESTES.md` | +bloco T13 (smoke test manual F32) |
| `TODO.md` | F32 → ✅ Concluído após validação |

---

## Convenções

- **Build canônico**: `cmake -B build_cxx23_strict -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON && cmake --build build_cxx23_strict -j`
- **Rodar todos os testes**: `ctest --test-dir build_cxx23_strict --output-on-failure`
- **Rodar um único teste**: `ctest --test-dir build_cxx23_strict -R <regex_nome> -V`
- **Workflow TDD**: red (escreve teste, roda, falha esperado) → green (implementação mínima, roda, passa) → commit. Sem refactor entre tasks salvo se descrito.
- **Conventional Commits** em pt-br: `feat(tema)`, `test(tema)`, `refactor(tema)`, `docs(tema)`, `chore(temas)`.

---

## Task 1: Estrutura de diretórios e chaves centralizadas

**Files:**
- Create: `src/apresentacao/configuracoes/chaves_settings.h`
- Create: `src/apresentacao/animacoes/.gitkeep`
- Create: `LICENSES/.gitkeep`
- Create: `resources/temas/.gitkeep`
- Create: `resources/temas/svgs/.gitkeep`

- [ ] **Step 1: Criar a árvore de diretórios**

```bash
mkdir -p src/apresentacao/configuracoes \
         src/apresentacao/animacoes \
         resources/temas/svgs \
         LICENSES
touch src/apresentacao/animacoes/.gitkeep \
      LICENSES/.gitkeep \
      resources/temas/.gitkeep \
      resources/temas/svgs/.gitkeep
```

- [ ] **Step 2: Criar `chaves_settings.h`**

Arquivo `src/apresentacao/configuracoes/chaves_settings.h`:

```cpp
#pragma once

// Chaves centralizadas de QSettings.
// Quando F31 (i18n) entrar, adicionar aqui kIdiomaLocale.
// Quando outras prefs aparecerem, segui o mesmo padrão "Grupo/chave".
namespace cfg {

inline constexpr auto kAparenciaModo = "Aparencia/modo";

} // namespace cfg
```

- [ ] **Step 3: Build de sanidade**

Run: `cmake -B build_cxx23_strict -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON && cmake --build build_cxx23_strict -j`
Expected: build completo sem mudança nos artefatos (header não é incluído por ninguém ainda).

- [ ] **Step 4: Commit**

```bash
git add src/apresentacao/configuracoes/chaves_settings.h \
        src/apresentacao/animacoes/.gitkeep \
        LICENSES/.gitkeep \
        resources/temas/.gitkeep \
        resources/temas/svgs/.gitkeep
git commit -m "$(cat <<'EOF'
chore(estrutura): F32 — criar diretórios para temas, animações, configurações e licenças

Reserva src/apresentacao/animacoes/ para F32.1 e src/apresentacao/configuracoes/
para chaves centralizadas de QSettings (A4). LICENSES/ vai receber breeze-icons.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 2: Tokens de cor novos — `hover`, `alternada`, `focusHalo`

**Files:**
- Modify: `src/apresentacao/tema/tema.h`
- Modify: `src/apresentacao/tema/tema.cpp`
- Create: `tests/test_tema.cpp`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Escrever os testes (RED)**

Arquivo novo `tests/test_tema.cpp`:

```cpp
#include "apresentacao/tema/tema.h"

#include <QTest>
#include <QObject>
#include <QString>

class TestTema : public QObject {
    Q_OBJECT
private slots:
    void hover_modoClaro_ehHexValido();
    void hover_modoEscuro_ehHexValido();
    void alternada_modoClaro_ehHexValido();
    void alternada_modoEscuro_ehHexValido();
    void focusHalo_modoClaro_ehHexValido();
    void focusHalo_modoEscuro_ehHexValido();
};

namespace {
bool ehHexValido(const QString& s) {
    return s.startsWith('#') && (s.size() == 7 || s.size() == 9);
}
} // anon

void TestTema::hover_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::hover()),
        qPrintable("hover claro=" + tema::hover()));
}
void TestTema::hover_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::hover()),
        qPrintable("hover escuro=" + tema::hover()));
}
void TestTema::alternada_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::alternada()),
        qPrintable("alternada claro=" + tema::alternada()));
}
void TestTema::alternada_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::alternada()),
        qPrintable("alternada escuro=" + tema::alternada()));
}
void TestTema::focusHalo_modoClaro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Claro);
    QVERIFY2(ehHexValido(tema::focusHalo()),
        qPrintable("focusHalo claro=" + tema::focusHalo()));
}
void TestTema::focusHalo_modoEscuro_ehHexValido() {
    tema::definirModo(tema::ModoTema::Escuro);
    QVERIFY2(ehHexValido(tema::focusHalo()),
        qPrintable("focusHalo escuro=" + tema::focusHalo()));
}

QTEST_GUILESS_MAIN(TestTema)
#include "test_tema.moc"
```

Adicionar a `tests/CMakeLists.txt` (após a última `adicionar_teste_widget`):

```cmake
adicionar_teste_widget(test_tema test_tema.cpp)
```

- [ ] **Step 2: Build + run, verificar falha de compilação esperada**

Run: `cmake --build build_cxx23_strict -j 2>&1 | tail -30`
Expected: erro tipo `'hover' is not a member of 'tema'` (ou equivalente). É a falha esperada (RED).

- [ ] **Step 3: Implementar tokens em `tema.h`**

Em `src/apresentacao/tema/tema.h`, dentro do `namespace tema`, **após** a linha `QString aviso();` adicionar:

```cpp
QString hover();      // tom intermediário entre fundo e superficie para :hover
QString alternada();  // alternate-background-color de tabelas
QString focusHalo();  // cor da borda 2px ao redor de inputs com foco
```

- [ ] **Step 4: Implementar em `tema.cpp`**

Em `src/apresentacao/tema/tema.cpp`, dentro do `namespace Cor`, **após** `AvisoEscuro`, adicionar:

```cpp
const QString HoverClaro       = QStringLiteral("#D0E9F6");
const QString HoverEscuro      = QStringLiteral("#3B4045");
const QString AlternadaClaro   = QStringLiteral("#F5F5F5");
const QString AlternadaEscuro  = QStringLiteral("#232629");
// FocusHalo é o mesmo acento — separado para que F32.1 possa interpolar com alpha
const QString FocusHaloClaro   = QStringLiteral("#3DAEE9");
const QString FocusHaloEscuro  = QStringLiteral("#3DAEE9");
```

E após o getter `branco()`, adicionar:

```cpp
QString hover()     { return eEscuro() ? Cor::HoverEscuro     : Cor::HoverClaro;     }
QString alternada() { return eEscuro() ? Cor::AlternadaEscuro : Cor::AlternadaClaro; }
QString focusHalo() { return eEscuro() ? Cor::FocusHaloEscuro : Cor::FocusHaloClaro; }
```

- [ ] **Step 5: Build + run o teste novo (GREEN)**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V`
Expected: 6 testes PASS.

- [ ] **Step 6: Run a suíte inteira para garantir zero regressão**

Run: `ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos os testes existentes (`test_tema_qss` etc) continuam PASS.

- [ ] **Step 7: Commit**

```bash
git add src/apresentacao/tema/tema.h \
        src/apresentacao/tema/tema.cpp \
        tests/test_tema.cpp \
        tests/CMakeLists.txt
git commit -m "$(cat <<'EOF'
feat(tema): F32 — adicionar tokens hover, alternada, focusHalo

Extrai cores hoje hardcoded inline em gerarQss/gerarPaleta para getters em
tema:: — pré-requisito para o template breeze.qss.in usar @TOKENS@ e para o
cumprimento estrito de CONTRACT.md §13.1 (cores só via tema::).

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 3: Overloads `QColor` para F32.1 (B2)

**Files:**
- Modify: `src/apresentacao/tema/tema.h`
- Modify: `src/apresentacao/tema/tema.cpp`
- Modify: `tests/test_tema.cpp`

- [ ] **Step 1: Escrever os testes (RED)**

Adicionar a `tests/test_tema.cpp`, dentro da classe `TestTema`:

```cpp
    void cor_acentoCor_igualAcentoStr();
    void cor_hoverCor_igualHoverStr();
    void cor_superficieCor_igualSuperficieStr();
```

E após a última implementação de slot, adicionar:

```cpp
void TestTema::cor_acentoCor_igualAcentoStr() {
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(tema::acentoCor(), QColor(tema::acento()));
}
void TestTema::cor_hoverCor_igualHoverStr() {
    tema::definirModo(tema::ModoTema::Claro);
    QCOMPARE(tema::hoverCor(), QColor(tema::hover()));
}
void TestTema::cor_superficieCor_igualSuperficieStr() {
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(tema::superficieCor(), QColor(tema::superficie()));
}
```

E adicionar `#include <QColor>` no topo do teste se não houver.

- [ ] **Step 2: Build + run, verificar erro de compilação esperado**

Run: `cmake --build build_cxx23_strict -j 2>&1 | tail -10`
Expected: erro `'acentoCor' is not a member of 'tema'`.

- [ ] **Step 3: Implementar overloads em `tema.h`**

Em `src/apresentacao/tema/tema.h`, **após** `QString focusHalo();` adicionar:

```cpp
// Overloads QColor — para F32.1 (QPropertyAnimation interpola QColor, não QString)
class QColor;
} // tema (fechar namespace temporariamente para forward decl)

#include <QColor>
namespace tema {

QColor acentoCor();
QColor hoverCor();
QColor superficieCor();
QColor fundoCor();
QColor textoCor();
QColor positivoCor();
QColor negativoCor();
```

(Se a forward declaration ficar feia, mover `#include <QColor>` para o topo do header — funcionalmente equivalente.)

**Versão alternativa, mais limpa**: simplesmente trocar o include do topo de `#include <QString>` para:

```cpp
#include <QString>
#include <QColor>
```

E adicionar os 7 declarations dentro do namespace tema, após `QString focusHalo();`.

- [ ] **Step 4: Implementar em `tema.cpp`**

Após o getter `focusHalo()`, adicionar:

```cpp
QColor acentoCor()     { return QColor(acento());     }
QColor hoverCor()      { return QColor(hover());      }
QColor superficieCor() { return QColor(superficie()); }
QColor fundoCor()      { return QColor(fundo());      }
QColor textoCor()      { return QColor(texto());      }
QColor positivoCor()   { return QColor(positivo());   }
QColor negativoCor()   { return QColor(negativo());   }
```

- [ ] **Step 5: Build + run os 3 testes novos (GREEN)**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V`
Expected: 9 testes PASS.

- [ ] **Step 6: Commit**

```bash
git add src/apresentacao/tema/tema.h \
        src/apresentacao/tema/tema.cpp \
        tests/test_tema.cpp
git commit -m "$(cat <<'EOF'
feat(tema): F32 — adicionar overloads QColor (affordance B2 para F32.1)

QPropertyAnimation interpola QColor, não QString. Disponibilizar os getters em
ambas formas custa ~10 linhas hoje e economiza parsing em runtime no F32.1.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 4: Singleton `tema::Notificador`

**Files:**
- Create: `src/apresentacao/tema/notificador.h`
- Create: `src/apresentacao/tema/notificador.cpp`
- Modify: `src/apresentacao/tema/tema.h`
- Modify: `src/apresentacao/tema/tema.cpp`
- Modify: `src/apresentacao/CMakeLists.txt`
- Modify: `tests/test_tema.cpp`

- [ ] **Step 1: Escrever os testes (RED)**

Adicionar a `tests/test_tema.cpp`:

```cpp
    void notificador_definirModo_emiteSinalUmaVez();
    void notificador_setarMesmoModo_naoReemite();
```

E os corpos:

```cpp
#include <QSignalSpy>

void TestTema::notificador_definirModo_emiteSinalUmaVez() {
    tema::definirModo(tema::ModoTema::Claro);  // estado inicial conhecido
    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    tema::definirModo(tema::ModoTema::Escuro);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).value<tema::ModoTema>(), tema::ModoTema::Escuro);
}

void TestTema::notificador_setarMesmoModo_naoReemite() {
    tema::definirModo(tema::ModoTema::Claro);
    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    tema::definirModo(tema::ModoTema::Claro);  // idempotente
    QCOMPARE(spy.count(), 0);
}
```

- [ ] **Step 2: Build, verificar erro esperado**

Run: `cmake --build build_cxx23_strict -j 2>&1 | tail -10`
Expected: erro `'Notificador' is not a member of 'tema'`.

- [ ] **Step 3: Criar `notificador.h`**

Arquivo `src/apresentacao/tema/notificador.h`:

```cpp
#pragma once

#include "apresentacao/tema/tema.h"

#include <QObject>

namespace tema {

// Singleton QObject que emite modoMudou(ModoTema) cada vez que tema::definirModo
// efetivamente troca o modo (idempotência: sem-op se modo == g_modo).
//
// Consumidores: header (#themeBtn) e DialogoConfiguracoes — ambos só atualizam
// o estado visual ao receber o sinal, NUNCA chamam definirModo de volta.
class Notificador : public QObject {
    Q_OBJECT
public:
    static Notificador& instancia();

signals:
    void modoMudou(ModoTema novo);

private:
    Notificador() = default;
};

// Atalho para uso direto.
Notificador& notificador();

} // namespace tema
```

- [ ] **Step 4: Criar `notificador.cpp`**

Arquivo `src/apresentacao/tema/notificador.cpp`:

```cpp
#include "apresentacao/tema/notificador.h"

namespace tema {

Notificador& Notificador::instancia()
{
    static Notificador inst;
    return inst;
}

Notificador& notificador()
{
    return Notificador::instancia();
}

} // namespace tema
```

- [ ] **Step 5: Registrar `ModoTema` para Qt's meta-object system**

Em `src/apresentacao/tema/tema.h`, **após** o `enum class ModoTema { ... };`, adicionar:

```cpp
} // tema (fechar para o macro funcionar)

Q_DECLARE_METATYPE(tema::ModoTema)

namespace tema {
```

(`Q_DECLARE_METATYPE` é necessário para `QSignalSpy` capturar o argumento via `QVariant`.)

- [ ] **Step 6: Modificar `tema::definirModo` para idempotência + emit**

Em `src/apresentacao/tema/tema.cpp`, substituir o `definirModo` atual:

```cpp
void definirModo(ModoTema modo)
{
    if (modo == g_modo) return;          // idempotência (B4 do design)
    g_modo = modo;
    QApplication::setPalette(gerarPaleta());
    qApp->setStyleSheet(gerarQss());
    emit Notificador::instancia().modoMudou(modo);
}
```

E **incluir** no topo de `tema.cpp`:

```cpp
#include "apresentacao/tema/notificador.h"
```

- [ ] **Step 7: Adicionar `notificador.cpp` ao CMake**

Em `src/apresentacao/CMakeLists.txt`, na lista de fontes, adicionar **logo após** `tema/tema.cpp`:

```cmake
    tema/notificador.cpp
```

- [ ] **Step 8: Build + run os testes**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V`
Expected: 11 testes PASS (incluindo os 2 novos).

- [ ] **Step 9: Run a suíte inteira**

Run: `ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos PASS.

- [ ] **Step 10: Commit**

```bash
git add src/apresentacao/tema/notificador.h \
        src/apresentacao/tema/notificador.cpp \
        src/apresentacao/tema/tema.h \
        src/apresentacao/tema/tema.cpp \
        src/apresentacao/CMakeLists.txt \
        tests/test_tema.cpp
git commit -m "$(cat <<'EOF'
feat(tema): F32 — singleton Notificador com sinal modoMudou(ModoTema)

definirModo agora é idempotente (sem-op se modo == atual) e emite modoMudou
após aplicar paleta e QSS. Permite sincronizar header (#themeBtn) e
DialogoConfiguracoes sem loop.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 5: Persistência via `QSettings`

**Files:**
- Modify: `src/apresentacao/tema/tema.cpp`
- Modify: `tests/test_tema.cpp`

- [ ] **Step 1: Escrever os testes (RED)**

Adicionar a `tests/test_tema.cpp`:

```cpp
    void definirModo_modoEscuro_persisteEmQSettings();
    void aplicar_lendoQSettings_restauraModoSalvo();

private:
    void limparSettings();
```

E corpos:

```cpp
#include <QSettings>
#include <QCoreApplication>
#include "apresentacao/configuracoes/chaves_settings.h"

void TestTema::limparSettings() {
    QSettings s;
    s.remove(cfg::kAparenciaModo);
    s.sync();
}

void TestTema::definirModo_modoEscuro_persisteEmQSettings() {
    QCoreApplication::setOrganizationName("ptcgviewer");
    QCoreApplication::setApplicationName("PokemonTCGViewer-test");
    limparSettings();

    tema::definirModo(tema::ModoTema::Escuro);

    QSettings s;
    QCOMPARE(s.value(cfg::kAparenciaModo).toString(), QStringLiteral("escuro"));
}

void TestTema::aplicar_lendoQSettings_restauraModoSalvo() {
    QCoreApplication::setOrganizationName("ptcgviewer");
    QCoreApplication::setApplicationName("PokemonTCGViewer-test");
    {
        QSettings s;
        s.setValue(cfg::kAparenciaModo, QStringLiteral("claro"));
        s.sync();
    }
    tema::aplicar();
    QCOMPARE(tema::modoAtual(), tema::ModoTema::Claro);
    limparSettings();
}
```

- [ ] **Step 2: Build, verificar falha esperada**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V 2>&1 | tail -20`
Expected: testes novos FAIL (atualmente `definirModo` não escreve QSettings, `aplicar` não lê).

- [ ] **Step 3: Implementar persistência em `definirModo`**

Em `src/apresentacao/tema/tema.cpp`, no topo, adicionar:

```cpp
#include "apresentacao/configuracoes/chaves_settings.h"
#include <QSettings>
```

Adicionar duas funções utilitárias **antes** de `definirModo`:

```cpp
namespace {
QString modoParaString(ModoTema m) {
    switch (m) {
        case ModoTema::Claro:  return QStringLiteral("claro");
        case ModoTema::Escuro: return QStringLiteral("escuro");
        case ModoTema::Auto:
        default:               return QStringLiteral("auto");
    }
}

ModoTema modoDeString(const QString& s) {
    if (s == QStringLiteral("claro"))  return ModoTema::Claro;
    if (s == QStringLiteral("escuro")) return ModoTema::Escuro;
    return ModoTema::Auto;
}
} // anon
```

(Esse `namespace { ... }` está dentro do `namespace tema` — `ModoTema` é resolvido sem qualificação. Se a ordem do código colocar isso antes da declaração de `ModoTema`, mover para depois.)

Atualizar `definirModo` para persistir após mudar `g_modo`:

```cpp
void definirModo(ModoTema modo)
{
    if (modo == g_modo) return;
    g_modo = modo;
    QSettings().setValue(cfg::kAparenciaModo, modoParaString(modo));
    QApplication::setPalette(gerarPaleta());
    qApp->setStyleSheet(gerarQss());
    emit Notificador::instancia().modoMudou(modo);
}
```

- [ ] **Step 4: Implementar leitura em `aplicar`**

Substituir o início de `aplicar()` para ler do QSettings antes de aplicar estilo:

```cpp
void aplicar()
{
    g_modo = modoDeString(
        QSettings().value(cfg::kAparenciaModo, QStringLiteral("auto")).toString()
    );

    QApplication::setStyle(
        new SemFocusStyle(QStyleFactory::create(QStringLiteral("Fusion"))));

    // ... (resto do aplicar atual permanece)
}
```

- [ ] **Step 5: Build + run testes**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V`
Expected: 13 testes PASS.

- [ ] **Step 6: Run a suíte inteira**

Run: `ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos PASS.

- [ ] **Step 7: Commit**

```bash
git add src/apresentacao/tema/tema.cpp tests/test_tema.cpp
git commit -m "$(cat <<'EOF'
feat(tema): F32 — persistir escolha de modo em QSettings

definirModo grava em Aparencia/modo via cfg::kAparenciaModo; aplicar lê no
boot com fallback "auto". Última escolha do usuário sobrevive ao restart.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 6: Criar template `breeze.qss.in`

**Files:**
- Create: `resources/temas/breeze.qss.in`
- Modify: `resources/recursos.qrc`

- [ ] **Step 1: Criar `breeze.qss.in` portado do `gerarQss` atual**

Conteúdo de `resources/temas/breeze.qss.in`:

```css
/* === Reset global ============================================ */
QWidget { font-family:"Inter"; font-size:13px; color:@TEXTO@; background-color:@FUNDO@; outline:0; }
QMainWindow, QDialog { background-color:@FUNDO@; }

/* === Containers ============================================== */
QFrame#surface { background-color:@SUPERFICIE@; border-radius:8px; border:1px solid @BORDA@; }
QFrame#separador { background-color:@BORDA@; border:none; min-height:1px; max-height:1px; }
QScrollArea { border:none; }

QGroupBox { border:1px solid @BORDA@; border-radius:6px; margin-top:1.2em; padding-top:8px; }
QGroupBox::title { subcontrol-origin:margin; subcontrol-position:top left;
    padding:0 6px; color:@SUBTEXTO@; font-size:11px; font-weight:600; }

/* === Tipografia ============================================== */
QLabel#titulo    { font-size:16px; font-weight:600; }
QLabel#subtitulo { font-size:12px; color:@SUBTEXTO@; }
QLabel#erro      { font-size:12px; color:@NEGATIVO@; }
QStatusBar { background-color:@FUNDO@; color:@SUBTEXTO@; border-top:1px solid @BORDA@; }

/* === Menus =================================================== */
QMenuBar { background-color:@FUNDO@; border-bottom:1px solid @BORDA@; padding:1px 0; }
QMenuBar::item { padding:4px 10px; background:transparent; border-radius:4px; }
QMenuBar::item:selected { background-color:@HOVER@; }
QMenuBar::item:pressed  { background-color:@BORDA@; }
QMenu { background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:6px; padding:4px 0; }
QMenu::item { padding:5px 28px 5px 16px; border-radius:4px; margin:1px 4px; }
QMenu::item:selected { background-color:@ACENTO@; color:@BRANCO@; }
QMenu::item:disabled { color:@SUBTEXTO@; }
QMenu::separator { height:1px; background:@BORDA@; margin:3px 8px; }
QMenu::indicator { width:14px; height:14px; }

/* === Botões ================================================== */
QPushButton#primary { background-color:@ACENTO@; color:@BRANCO@; border:none;
    border-radius:6px; padding:6px 18px; font-weight:500; }
QPushButton#primary:hover   { background-color:@ACENTO_HOVER@; }
QPushButton#primary:pressed { background-color:@ACENTO_PRESSED@; }
QPushButton#primary:disabled { background-color:@SUBTEXTO@; color:@BORDA@; }

QPushButton#danger { background-color:@NEGATIVO@; color:@BRANCO@; border:none;
    border-radius:6px; padding:5px 14px; }
QPushButton#danger:hover   { background-color:@NEGATIVO_HOVER@; }
QPushButton#danger:pressed { background-color:@NEGATIVO_PRESSED@; }

QPushButton { background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:6px;
    padding:5px 14px; color:@TEXTO@; }
QPushButton:hover   { border-color:@ACENTO@; color:@ACENTO@; background-color:@HOVER@; }
QPushButton:pressed { background-color:@BORDA@; color:@TEXTO@; }
QPushButton:disabled { color:@SUBTEXTO@; border-color:@BORDA@; }

QPushButton#chip { background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:13px;
    padding:3px 14px; color:@SUBTEXTO@; font-size:12px; font-weight:500; min-height:26px; }
QPushButton#chip:checked { background-color:@ACENTO@; border-color:@ACENTO@; color:@BRANCO@; font-weight:600; }
QPushButton#chip:hover:!checked { border-color:@ACENTO@; color:@TEXTO@; background-color:@HOVER@; }
QPushButton#chip:pressed { background-color:@BORDA@; }

QPushButton#reload { background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:6px;
    font-size:18px; color:@SUBTEXTO@; padding:0; min-width:40px; min-height:40px; }
QPushButton#reload:hover   { border-color:@ACENTO@; color:@ACENTO@; background-color:@HOVER@; }
QPushButton#reload:pressed { background-color:@BORDA@; }

/* === ToolButtons ============================================= */
QWidget#splashSearch { background-color:rgba(255,255,255,210); border:none; border-radius:26px; }
QWidget#splashSearch QLineEdit { color:#232629; selection-background-color:@ACENTO@;
    border:none; background:transparent; }

QToolButton#themeBtn { border:none; padding:4px; border-radius:4px;
    min-width:36px; min-height:36px; background:transparent; }
QToolButton#themeBtn:hover   { background-color:@HOVER@; }
QToolButton#themeBtn:pressed { background-color:@BORDA@; }

QToolButton#novaAba { background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:4px;
    padding:2px; font-size:18px; font-weight:bold; color:@TEXTO@;
    min-width:30px; min-height:30px; }
QToolButton#novaAba:hover   { border-color:@ACENTO@; color:@ACENTO@; background-color:@HOVER@; }
QToolButton#novaAba:pressed { background-color:@BORDA@; }

/* === Inputs ================================================== */
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QDateEdit {
    background-color:@SUPERFICIE@; border:1px solid @BORDA@; border-radius:6px;
    padding:5px 8px; color:@TEXTO@; selection-background-color:@ACENTO@; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QComboBox:focus, QDateEdit:focus { border:2px solid @FOCUS_HALO@; padding:4px 7px; }

QComboBox::drop-down { border:none; width:20px; }
QComboBox::down-arrow { width:10px; height:10px; }
QComboBox QAbstractItemView { background:@SUPERFICIE@; border:1px solid @BORDA@;
    selection-background-color:@ACENTO@; selection-color:@BRANCO@; }

QCheckBox { color:@TEXTO@; spacing:6px; }
QCheckBox::indicator { width:14px; height:14px; }
QRadioButton { color:@TEXTO@; spacing:6px; }
QRadioButton::indicator { width:14px; height:14px; }

/* === Tabelas e abas ========================================== */
QTableWidget { background-color:@SUPERFICIE@; alternate-background-color:@ALTERNADA@;
    gridline-color:@BORDA@; border:1px solid @BORDA@; border-radius:0px; }
QTableWidget::item { padding:4px 8px; min-height:34px; border:none; }
QTableWidget::item:selected { background-color:@ACENTO@; color:@BRANCO@; }
QHeaderView { background-color:@FUNDO@; }
QHeaderView::section { background-color:@FUNDO@; border:none;
    border-right:1px solid @BORDA@; border-bottom:2px solid @ACENTO@;
    padding:6px 8px; font-weight:600; color:@TEXTO@; font-size:12px; }
QHeaderView::section:hover { color:@ACENTO@; }

QTabWidget::pane { background-color:@FUNDO@; border:1px solid @BORDA@; border-top:none; }
QTabBar::tab { background-color:@FUNDO@; color:@SUBTEXTO@; padding:7px 20px; border:1px solid @BORDA@;
    border-bottom:none; border-top-left-radius:5px; border-top-right-radius:5px; margin-right:2px; }
QTabBar::tab:selected { background-color:@FUNDO@; color:@TEXTO@; border-top:2px solid @ACENTO@; margin-top:-1px; }
QTabBar::tab:hover:!selected { background-color:@HOVER@; color:@TEXTO@; }
QTabBar::close-button:hover { background:@NEGATIVO@; border-radius:3px; }

/* === Scrollbars ============================================== */
QScrollBar:vertical   { background:@FUNDO@; width:8px;  margin:0; }
QScrollBar:horizontal { background:@FUNDO@; height:8px; margin:0; }
QScrollBar::handle:vertical   { background:@BORDA@; border-radius:4px; min-height:20px; }
QScrollBar::handle:horizontal { background:@BORDA@; border-radius:4px; min-width:20px; }
QScrollBar::handle:hover { background:@SUBTEXTO@; }
QScrollBar::add-line, QScrollBar::sub-line { height:0; width:0; }

/* === Diálogos ================================================ */
QDialogButtonBox QPushButton { min-width:80px; }
```

- [ ] **Step 2: Adicionar prefixo `/temas` ao `recursos.qrc`**

Em `resources/recursos.qrc`, adicionar **antes** de `</RCC>`:

```xml
    <qresource prefix="/temas">
        <file alias="breeze.qss.in">temas/breeze.qss.in</file>
    </qresource>
```

- [ ] **Step 3: Build de sanidade**

Run: `cmake --build build_cxx23_strict -j`
Expected: build completo. AUTORCC re-gera o `.qrc` embutido.

- [ ] **Step 4: Commit**

```bash
git add resources/temas/breeze.qss.in resources/recursos.qrc
git commit -m "$(cat <<'EOF'
feat(temas): F32 — template breeze.qss.in com placeholders @TOKEN@

Porta o QSS hoje em strings C++ dentro de tema.cpp para arquivo embutido via
QResource. Adiciona focus halo (border 2px @FOCUS_HALO@) em inputs como primeiro
refinamento Breeze. Não substitui o gerarQss atual ainda — substituição vem na
Task 9 após o substituidor de tokens estar testado.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 7: `carregarTemplate` + `substituirTokens` (TDD)

**Files:**
- Modify: `src/apresentacao/tema/tema.h`
- Modify: `src/apresentacao/tema/tema.cpp`
- Modify: `tests/test_tema.cpp`

- [ ] **Step 1: Escrever os testes (RED)**

Adicionar a `tests/test_tema.cpp`:

```cpp
    void carregarTemplate_resourceExiste_retornaConteudoNaoVazio();
    void substituirTokens_modoClaro_naoSobraNenhumToken();
    void substituirTokens_modoEscuro_naoSobraNenhumToken();
```

E:

```cpp
#include <QRegularExpression>

void TestTema::carregarTemplate_resourceExiste_retornaConteudoNaoVazio() {
    const QString tpl = tema::carregarTemplate();
    QVERIFY(!tpl.isEmpty());
    QVERIFY(tpl.contains("@ACENTO@"));   // sanidade do template
    QVERIFY(tpl.contains("@FUNDO@"));
}

void TestTema::substituirTokens_modoClaro_naoSobraNenhumToken() {
    tema::definirModo(tema::ModoTema::Claro);
    const QString resultado = tema::substituirTokens(tema::carregarTemplate());
    static const QRegularExpression token(QStringLiteral("@[A-Z_]+@"));
    QVERIFY2(!token.match(resultado).hasMatch(),
        qPrintable("token não substituído em modoClaro: "
                   + token.match(resultado).captured()));
}

void TestTema::substituirTokens_modoEscuro_naoSobraNenhumToken() {
    tema::definirModo(tema::ModoTema::Escuro);
    const QString resultado = tema::substituirTokens(tema::carregarTemplate());
    static const QRegularExpression token(QStringLiteral("@[A-Z_]+@"));
    QVERIFY2(!token.match(resultado).hasMatch(),
        qPrintable("token não substituído em modoEscuro: "
                   + token.match(resultado).captured()));
}
```

- [ ] **Step 2: Build, verificar erro esperado**

Run: `cmake --build build_cxx23_strict -j 2>&1 | tail -10`
Expected: `'carregarTemplate' is not a member of 'tema'`.

- [ ] **Step 3: Declarar funções em `tema.h`**

Em `src/apresentacao/tema/tema.h`, dentro do `namespace tema`, **antes** de `} // namespace tema`, adicionar:

```cpp
// Carrega o template :/temas/breeze.qss.in (qFatal se ausente).
QString carregarTemplate();

// Substitui @TOKEN@ pelos valores correntes dos getters de tema.
QString substituirTokens(const QString& template_qss);
```

- [ ] **Step 4: Implementar em `tema.cpp`**

Adicionar `#include <QFile>` no topo de `tema.cpp` se não houver.

Adicionar **antes** de `gerarQss()`:

```cpp
QString carregarTemplate()
{
    QFile f(QStringLiteral(":/temas/breeze.qss.in"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qFatal("F32: nao foi possivel abrir :/temas/breeze.qss.in — "
               "recurso ausente ou .qrc nao registrado.");
    }
    return QString::fromUtf8(f.readAll());
}

QString substituirTokens(const QString& template_qss)
{
    QString r = template_qss;
    r.replace(QStringLiteral("@TEXTO@"),           texto());
    r.replace(QStringLiteral("@SUBTEXTO@"),        subTexto());
    r.replace(QStringLiteral("@FUNDO@"),           fundo());
    r.replace(QStringLiteral("@SUPERFICIE@"),      superficie());
    r.replace(QStringLiteral("@ALTERNADA@"),       alternada());
    r.replace(QStringLiteral("@BORDA@"),           borda());
    r.replace(QStringLiteral("@ACENTO_HOVER@"),    Cor::AcentoHover);
    r.replace(QStringLiteral("@ACENTO_PRESSED@"),  Cor::AcentoPressed);
    r.replace(QStringLiteral("@ACENTO@"),          acento());
    r.replace(QStringLiteral("@HOVER@"),           hover());
    r.replace(QStringLiteral("@POSITIVO@"),        positivo());
    r.replace(QStringLiteral("@NEGATIVO_HOVER@"),  Cor::NegativoHover);
    r.replace(QStringLiteral("@NEGATIVO_PRESSED@"),Cor::NegativoPressed);
    r.replace(QStringLiteral("@NEGATIVO@"),        negativo());
    r.replace(QStringLiteral("@AVISO@"),           aviso());
    r.replace(QStringLiteral("@BRANCO@"),          branco());
    r.replace(QStringLiteral("@FOCUS_HALO@"),      focusHalo());
    return r;
}
```

**Atenção à ordem**: `@ACENTO_HOVER@` e `@ACENTO_PRESSED@` precisam ser substituídos **antes** de `@ACENTO@`, senão `replace("@ACENTO@", ...)` consome o prefixo `@ACENTO` e quebra os outros. Mesma regra para `@NEGATIVO_*` antes de `@NEGATIVO@`. Se essa ordem ficar frágil, considerar usar `QRegularExpression` com `\bACENTO\b`, mas a ordem manual é mais simples e o teste T2/T3 detecta qualquer quebra.

- [ ] **Step 5: Build + run os 3 testes**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R test_tema$ -V`
Expected: 16 testes PASS.

- [ ] **Step 6: Commit**

```bash
git add src/apresentacao/tema/tema.h src/apresentacao/tema/tema.cpp tests/test_tema.cpp
git commit -m "$(cat <<'EOF'
feat(tema): F32 — carregarTemplate + substituirTokens (T1, T2, T3)

Implementa carregamento via QResource e substituição estrita de placeholders
@TOKEN@. Teste T2/T3 garante via regex que nenhum token sobra após substituição
(detecta typo no template e ordem incorreta de replace).

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 8: Refatorar `tema::aplicar` para usar template

**Files:**
- Modify: `src/apresentacao/tema/tema.cpp`

- [ ] **Step 1: Substituir `gerarQss` para usar template**

Em `src/apresentacao/tema/tema.cpp`, substituir a implementação **inteira** de `QString gerarQss()` (e as funções helpers `qssGlobal`, `qssBotoes`, `qssToolButtons`, `qssEntradas`, `qssTabelaEAbas`, `qssExtras`, e a struct `PaletaQss`) por:

```cpp
QString gerarQss()
{
    return substituirTokens(carregarTemplate());
}
```

Apagar todo o bloco `struct PaletaQss { ... };` e os helpers `qssGlobal`/`qssBotoes`/`qssToolButtons`/`qssEntradas`/`qssTabelaEAbas`/`qssExtras` — não são mais usados.

- [ ] **Step 2: Build + run testes existentes (não-regressão)**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: **todos os testes PASS**, incluindo `test_tema_qss` que valida ausência de warnings de `QString::arg` e existência de `:hover`/`:pressed` distintos para `#primary` e `#danger`. Esses agora vêm do template — confirma que o template está semanticamente equivalente ao QSS antigo.

- [ ] **Step 3: Sanidade visual rápida (smoke manual quick)**

Run: `./build_cxx23_strict/src/main/PokemonTCGViewer &` (background; fecha com `kill %1` quando terminar a inspeção visual)
Expected: app abre, layout normal, sem crash. Header e abas têm aparência idêntica ao antes (template é cópia fiel + focus halo nos inputs). O foco em um QLineEdit agora mostra borda 2px do acento.

- [ ] **Step 4: Commit**

```bash
git add src/apresentacao/tema/tema.cpp
git commit -m "$(cat <<'EOF'
refactor(tema): F32 — gerarQss agora usa template embutido

Remove ~150 linhas de QStringLiteral e a struct PaletaQss + 6 helpers
qssGlobal/qssBotoes/qssToolButtons/qssEntradas/qssTabelaEAbas/qssExtras.
gerarQss vira one-liner: substituirTokens(carregarTemplate()). Testes
test_tema_qss continuam passando — template é semanticamente equivalente.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 9: SVGs Breeze — assets, registro e referências no template

**Files:**
- Create: 7 SVGs em `resources/temas/svgs/`
- Modify: `resources/recursos.qrc`
- Modify: `resources/temas/breeze.qss.in`

- [ ] **Step 1: Criar `radio-on.svg`**

Arquivo `resources/temas/svgs/radio-on.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
  <circle cx="8" cy="8" r="7" fill="none" stroke="#3DAEE9" stroke-width="2"/>
  <circle cx="8" cy="8" r="3.5" fill="#3DAEE9"/>
</svg>
```

- [ ] **Step 2: Criar `radio-off.svg`**

Arquivo `resources/temas/svgs/radio-off.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
  <circle cx="8" cy="8" r="7" fill="none" stroke="#7F8C8D" stroke-width="1.5"/>
</svg>
```

- [ ] **Step 3: Criar `check-on.svg`**

Arquivo `resources/temas/svgs/check-on.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
  <rect x="1" y="1" width="14" height="14" rx="2" fill="#3DAEE9" stroke="#3DAEE9"/>
  <path d="M4 8 L7 11 L12 5" fill="none" stroke="#FFFFFF" stroke-width="2"
        stroke-linecap="round" stroke-linejoin="round"/>
</svg>
```

- [ ] **Step 4: Criar `check-off.svg`**

Arquivo `resources/temas/svgs/check-off.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
  <rect x="1" y="1" width="14" height="14" rx="2" fill="none"
        stroke="#7F8C8D" stroke-width="1.5"/>
</svg>
```

- [ ] **Step 5: Criar `arrow-down.svg`**

Arquivo `resources/temas/svgs/arrow-down.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10">
  <path d="M1 3 L5 7 L9 3" fill="none" stroke="#7F8C8D" stroke-width="1.5"
        stroke-linecap="round" stroke-linejoin="round"/>
</svg>
```

- [ ] **Step 6: Criar `arrow-up.svg`**

Arquivo `resources/temas/svgs/arrow-up.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10">
  <path d="M1 7 L5 3 L9 7" fill="none" stroke="#7F8C8D" stroke-width="1.5"
        stroke-linecap="round" stroke-linejoin="round"/>
</svg>
```

- [ ] **Step 7: Criar `close.svg`**

Arquivo `resources/temas/svgs/close.svg`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10">
  <path d="M2 2 L8 8 M8 2 L2 8" fill="none" stroke="#7F8C8D" stroke-width="1.5"
        stroke-linecap="round"/>
</svg>
```

- [ ] **Step 8: Registrar SVGs no `.qrc`**

Em `resources/recursos.qrc`, dentro do `<qresource prefix="/temas">` criado na Task 6, **adicionar**:

```xml
        <file alias="svgs/radio-on.svg">temas/svgs/radio-on.svg</file>
        <file alias="svgs/radio-off.svg">temas/svgs/radio-off.svg</file>
        <file alias="svgs/check-on.svg">temas/svgs/check-on.svg</file>
        <file alias="svgs/check-off.svg">temas/svgs/check-off.svg</file>
        <file alias="svgs/arrow-down.svg">temas/svgs/arrow-down.svg</file>
        <file alias="svgs/arrow-up.svg">temas/svgs/arrow-up.svg</file>
        <file alias="svgs/close.svg">temas/svgs/close.svg</file>
```

- [ ] **Step 9: Atualizar `breeze.qss.in` para referenciar os SVGs**

Em `resources/temas/breeze.qss.in`, **substituir** os 4 blocos abaixo:

Substituir:
```css
QComboBox::down-arrow { width:10px; height:10px; }
```
Por:
```css
QComboBox::down-arrow { width:10px; height:10px; image:url(:/temas/svgs/arrow-down.svg); }
QSpinBox::down-arrow, QDateEdit::down-arrow { image:url(:/temas/svgs/arrow-down.svg); width:10px; height:10px; }
QSpinBox::up-arrow,   QDateEdit::up-arrow   { image:url(:/temas/svgs/arrow-up.svg);   width:10px; height:10px; }
```

Substituir:
```css
QCheckBox::indicator { width:14px; height:14px; }
```
Por:
```css
QCheckBox::indicator           { width:14px; height:14px; image:url(:/temas/svgs/check-off.svg); }
QCheckBox::indicator:checked   { image:url(:/temas/svgs/check-on.svg); }
```

Substituir:
```css
QRadioButton::indicator { width:14px; height:14px; }
```
Por:
```css
QRadioButton::indicator         { width:14px; height:14px; image:url(:/temas/svgs/radio-off.svg); }
QRadioButton::indicator:checked { image:url(:/temas/svgs/radio-on.svg); }
```

Substituir:
```css
QTabBar::close-button:hover { background:@NEGATIVO@; border-radius:3px; }
```
Por:
```css
QTabBar::close-button         { image:url(:/temas/svgs/close.svg); subcontrol-position:right; padding:2px; }
QTabBar::close-button:hover   { background:@NEGATIVO@; border-radius:3px; }
```

- [ ] **Step 10: Build + smoke visual**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos os testes PASS (regex de tokens não bate em `:/temas/svgs/...` porque não tem `@`).

Run: `./build_cxx23_strict/src/main/PokemonTCGViewer &`
Expected: combobox/spinbox mostram seta SVG, checkbox/radio mostram indicador SVG, fechar de aba mostra X. Comparar com aparência anterior — diferença visível e melhor.

- [ ] **Step 11: Commit**

```bash
git add resources/temas/svgs/ resources/recursos.qrc resources/temas/breeze.qss.in
git commit -m "$(cat <<'EOF'
feat(temas): F32 — embutir 7 SVGs Breeze para indicators

radio/check/arrow/close em :/temas/svgs/ usados via image:url() em
QCheckBox::indicator, QRadioButton::indicator, QComboBox::down-arrow,
QSpinBox::up/down-arrow, QTabBar::close-button. Cores fixas no SVG (paleta
Breeze padrão) — funcionam em ambos os modos. Origem inspirada em KDE
breeze-icons (LGPL-3, ver LICENSES/).

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 10: `DialogoConfiguracoes` — grupo "Aparência" (TDD)

**Files:**
- Modify: `src/apresentacao/dialogos/dialogo_configuracoes.h`
- Modify: `src/apresentacao/dialogos/dialogo_configuracoes.cpp`
- Create: `tests/test_dialogo_configuracoes_aparencia.cpp`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Escrever os testes (RED)**

Arquivo novo `tests/test_dialogo_configuracoes_aparencia.cpp`:

```cpp
#include "apresentacao/dialogos/dialogo_configuracoes.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"
#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QTest>
#include <QObject>
#include <QSignalSpy>
#include <QRadioButton>

namespace {
class ChavesFake : public dominio::IGerenciadorChaves {
public:
    bool salvarChave(const QString&, const QString&) override { return true; }
    QString recuperarChave(const QString&) override { return {}; }
    bool removerChave(const QString&) override { return true; }
};
} // anon

class TestDialogoConfiguracoesAparencia : public QObject {
    Q_OBJECT
private slots:
    void aberturaModoEscuro_radioEscuroChecked();
    void clickRadioClaro_aplicaTemaImediatamente();
};

void TestDialogoConfiguracoesAparencia::aberturaModoEscuro_radioEscuroChecked() {
    tema::definirModo(tema::ModoTema::Escuro);
    ChavesFake chaves;
    apresentacao::DialogoConfiguracoes dlg(chaves);
    auto* radio = dlg.findChild<QRadioButton*>("aparenciaRadioEscuro");
    QVERIFY2(radio, "QRadioButton aparenciaRadioEscuro não encontrado");
    QVERIFY(radio->isChecked());
}

void TestDialogoConfiguracoesAparencia::clickRadioClaro_aplicaTemaImediatamente() {
    tema::definirModo(tema::ModoTema::Escuro);
    ChavesFake chaves;
    apresentacao::DialogoConfiguracoes dlg(chaves);

    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    auto* radio = dlg.findChild<QRadioButton*>("aparenciaRadioClaro");
    QVERIFY(radio);
    radio->setChecked(true);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).value<tema::ModoTema>(), tema::ModoTema::Claro);
    QCOMPARE(tema::modoAtual(), tema::ModoTema::Claro);
}

QTEST_MAIN(TestDialogoConfiguracoesAparencia)
#include "test_dialogo_configuracoes_aparencia.moc"
```

Adicionar a `tests/CMakeLists.txt`:

```cmake
adicionar_teste_widget(test_dialogo_configuracoes_aparencia test_dialogo_configuracoes_aparencia.cpp)
```

- [ ] **Step 2: Build, verificar falha esperada**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R aparencia -V 2>&1 | tail -20`
Expected: testes FAIL com `aparenciaRadioEscuro não encontrado` (radios ainda não existem).

- [ ] **Step 3: Atualizar `dialogo_configuracoes.h`**

Substituir o conteúdo de `src/apresentacao/dialogos/dialogo_configuracoes.h`:

```cpp
#pragma once

#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QGroupBox>
#include <QRadioButton>
#include <QButtonGroup>

namespace apresentacao {

// Diálogo de configurações: APIs + Aparência.
// Aparência aplica imediatamente (não atrelado a Salvar/Cancelar) — espelha o
// comportamento do botão #themeBtn da janela principal.
class DialogoConfiguracoes : public QDialog {
    Q_OBJECT
public:
    explicit DialogoConfiguracoes(
        dominio::IGerenciadorChaves& chaves,
        QWidget* parent = nullptr
    );

protected:
    void changeEvent(QEvent* e) override;

private slots:
    void salvar();
    void limparChave(const QString& id_servico);

private:
    void configurarLayout();
    void retranslateUi();
    void carregarChavesSalvas();
    void sincronizarRadioComModo();

    dominio::IGerenciadorChaves& m_chaves;

    // Limitless TCG
    QLineEdit* m_campo_limitless{nullptr};
    QLabel*    m_status_limitless{nullptr};

    // Aparência (F32)
    QGroupBox*    m_grupo_aparencia{nullptr};
    QLabel*       m_lbl_aparencia_descricao{nullptr};
    QRadioButton* m_radio_claro{nullptr};
    QRadioButton* m_radio_escuro{nullptr};
    QRadioButton* m_radio_auto{nullptr};
    QButtonGroup* m_grupo_radio_aparencia{nullptr};

    // Labels que mudam com idioma — referenciados em retranslateUi (A2)
    QGroupBox* m_grupo_info{nullptr};
    QLabel*    m_lbl_tcgdex{nullptr};
    QLabel*    m_lbl_scrydex{nullptr};
    QGroupBox* m_grupo_limitless{nullptr};
    QLabel*    m_lbl_limitless_nota{nullptr};
    QPushButton* m_btn_salvar{nullptr};
    QPushButton* m_btn_cancelar{nullptr};
    QPushButton* m_btn_limpar_limitless{nullptr};
};

} // namespace apresentacao
```

E adicionar no topo o include:
```cpp
#include <QPushButton>
```

- [ ] **Step 4: Reescrever `dialogo_configuracoes.cpp` com retranslateUi**

Substituir conteúdo de `src/apresentacao/dialogos/dialogo_configuracoes.cpp`:

```cpp
#include "dialogo_configuracoes.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QApplication>
#include <QEvent>

namespace apresentacao {

DialogoConfiguracoes::DialogoConfiguracoes(
    dominio::IGerenciadorChaves& chaves,
    QWidget* parent)
    : QDialog(parent), m_chaves(chaves)
{
    setMinimumWidth(500);
    configurarLayout();
    retranslateUi();
    carregarChavesSalvas();
    sincronizarRadioComModo();

    // Sincronização com o #themeBtn do header (B1 + design §Sincronização).
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { sincronizarRadioComModo(); });
}

void DialogoConfiguracoes::changeEvent(QEvent* e)
{
    if (e->type() == QEvent::LanguageChange) retranslateUi();   // A2
    QDialog::changeEvent(e);
}

void DialogoConfiguracoes::configurarLayout()
{
    auto* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setSpacing(12);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);

    // --- Grupo: APIs sem chave ---
    m_grupo_info = new QGroupBox(this);
    auto* layoutInfo = new QVBoxLayout(m_grupo_info);
    m_lbl_tcgdex  = new QLabel(this);
    m_lbl_scrydex = new QLabel(this);
    m_lbl_tcgdex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    m_lbl_scrydex->setStyleSheet(QString("color: %1;").arg(tema::positivo()));
    layoutInfo->addWidget(m_lbl_tcgdex);
    layoutInfo->addWidget(m_lbl_scrydex);
    layoutPrincipal->addWidget(m_grupo_info);

    // --- Grupo: Limitless ---
    m_grupo_limitless = new QGroupBox(this);
    auto* layoutLimitless = new QFormLayout(m_grupo_limitless);
    layoutLimitless->setSpacing(8);

    m_campo_limitless = new QLineEdit(this);
    m_campo_limitless->setEchoMode(QLineEdit::Password);

    m_status_limitless = new QLabel(this);
    m_status_limitless->setStyleSheet(
        QString("color: %1; font-size: 12px;").arg(tema::subTexto()));

    m_btn_limpar_limitless = new QPushButton(this);
    m_btn_limpar_limitless->setObjectName("danger");
    connect(m_btn_limpar_limitless, &QPushButton::clicked, this, [this]() {
        limparChave("limitless");
    });

    auto* layoutStatusLimitless = new QHBoxLayout();
    layoutStatusLimitless->addWidget(m_status_limitless);
    layoutStatusLimitless->addStretch();
    layoutStatusLimitless->addWidget(m_btn_limpar_limitless);

    layoutLimitless->addRow(QStringLiteral("API Key:"), m_campo_limitless);
    layoutLimitless->addRow(QString(), layoutStatusLimitless);

    m_lbl_limitless_nota = new QLabel(this);
    m_lbl_limitless_nota->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_limitless_nota->setWordWrap(true);
    layoutLimitless->addRow(m_lbl_limitless_nota);

    layoutPrincipal->addWidget(m_grupo_limitless);

    // --- Grupo: Aparência (F32) ---
    m_grupo_aparencia = new QGroupBox(this);
    auto* layoutAparencia = new QVBoxLayout(m_grupo_aparencia);

    m_lbl_aparencia_descricao = new QLabel(this);
    m_lbl_aparencia_descricao->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
    m_lbl_aparencia_descricao->setWordWrap(true);
    layoutAparencia->addWidget(m_lbl_aparencia_descricao);

    m_radio_claro  = new QRadioButton(this);
    m_radio_escuro = new QRadioButton(this);
    m_radio_auto   = new QRadioButton(this);
    m_radio_claro->setObjectName("aparenciaRadioClaro");     // B1
    m_radio_escuro->setObjectName("aparenciaRadioEscuro");   // B1
    m_radio_auto->setObjectName("aparenciaRadioAuto");       // B1

    m_grupo_radio_aparencia = new QButtonGroup(this);
    m_grupo_radio_aparencia->addButton(m_radio_claro,  0);
    m_grupo_radio_aparencia->addButton(m_radio_escuro, 1);
    m_grupo_radio_aparencia->addButton(m_radio_auto,   2);

    layoutAparencia->addWidget(m_radio_claro);
    layoutAparencia->addWidget(m_radio_escuro);
    layoutAparencia->addWidget(m_radio_auto);

    connect(m_grupo_radio_aparencia, &QButtonGroup::idClicked, this, [](int id) {
        using M = tema::ModoTema;
        switch (id) {
            case 0: tema::definirModo(M::Claro);  break;
            case 1: tema::definirModo(M::Escuro); break;
            case 2: tema::definirModo(M::Auto);   break;
        }
    });

    layoutPrincipal->addWidget(m_grupo_aparencia);

    // --- Botões ---
    m_btn_salvar = new QPushButton(this);
    m_btn_salvar->setObjectName("primary");
    connect(m_btn_salvar, &QPushButton::clicked, this, &DialogoConfiguracoes::salvar);

    m_btn_cancelar = new QPushButton(this);
    connect(m_btn_cancelar, &QPushButton::clicked, this, &QDialog::reject);

    auto* layoutBotoes = new QHBoxLayout();
    layoutBotoes->addStretch();
    layoutBotoes->addWidget(m_btn_cancelar);
    layoutBotoes->addWidget(m_btn_salvar);
    layoutPrincipal->addLayout(layoutBotoes);
}

void DialogoConfiguracoes::retranslateUi()
{
    // A1 + A2: todas as strings visíveis com tr() + contexto, num único método
    // chamado em changeEvent(LanguageChange) e no construtor.
    setWindowTitle(tr("Configurações"));

    m_grupo_info->setTitle(tr("APIs públicas (sem chave necessária)"));
    m_lbl_tcgdex->setText( tr("TCGdex  —  api.tcgdex.net/v2  (primária)"));
    m_lbl_scrydex->setText(tr("Scrydex  —  api.scrydex.com/pokemon/v1  (fallback)"));

    m_grupo_limitless->setTitle(tr("Limitless TCG — play.limitlesstcg.com/api"));
    m_campo_limitless->setPlaceholderText(
        tr("Cole sua API Key aqui (opcional — eleva rate limit)"));
    m_status_limitless->setText(tr("Nenhuma chave salva"));
    m_btn_limpar_limitless->setText(tr("Remover chave"));
    m_lbl_limitless_nota->setText(
        tr("Sem chave: rate limit padrão — resultados de torneios disponíveis.\n"
           "Com chave aprovada: limite elevado + endpoint /decks disponível."));

    m_grupo_aparencia->setTitle(tr("Aparência"));
    m_lbl_aparencia_descricao->setText(
        tr("Tema do app. \"Automático\" segue a configuração do sistema."));
    m_radio_claro->setText( tr("Claro",      "tema: forçar Light"));
    m_radio_escuro->setText(tr("Escuro",     "tema: forçar Dark"));
    m_radio_auto->setText(  tr("Automático", "tema: seguir SO"));

    m_btn_salvar->setText(  tr("Salvar configurações"));
    m_btn_cancelar->setText(tr("Cancelar"));
}

void DialogoConfiguracoes::carregarChavesSalvas()
{
    const QString chave = m_chaves.recuperarChave("limitless");
    if (!chave.isEmpty()) {
        m_campo_limitless->setPlaceholderText(tr("Chave salva (oculta por segurança)"));
        m_status_limitless->setText(tr("Chave configurada"));
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::positivo()));
    }
}

void DialogoConfiguracoes::sincronizarRadioComModo()
{
    using M = tema::ModoTema;
    QRadioButton* alvo = nullptr;
    switch (tema::modoAtual()) {
        case M::Claro:  alvo = m_radio_claro;  break;
        case M::Escuro: alvo = m_radio_escuro; break;
        case M::Auto:   alvo = m_radio_auto;   break;
    }
    if (!alvo || alvo->isChecked()) return;
    QSignalBlocker bloq(m_grupo_radio_aparencia);
    alvo->setChecked(true);
}

void DialogoConfiguracoes::salvar()
{
    const QString chave = m_campo_limitless->text().trimmed();

    if (!chave.isEmpty()) {
        if (m_chaves.salvarChave("limitless", chave)) {
            m_campo_limitless->clear();
            m_campo_limitless->setPlaceholderText(tr("Chave salva (oculta por segurança)"));
            m_status_limitless->setText(tr("Chave configurada"));
            m_status_limitless->setStyleSheet(
                QString("color: %1; font-size: 12px;").arg(tema::positivo()));
            QMessageBox::information(this, tr("Salvo"),
                tr("Chave da API Limitless TCG salva com criptografia AES-256."));
        } else {
            QMessageBox::warning(this, tr("Erro"),
                tr("Falha ao salvar a chave no banco de dados."));
        }
    }

    accept();
}

void DialogoConfiguracoes::limparChave(const QString& id_servico)
{
    if (m_chaves.removerChave(id_servico)) {
        m_campo_limitless->clear();
        m_campo_limitless->setPlaceholderText(tr("Cole sua API Key aqui (opcional)"));
        m_status_limitless->setText(tr("Nenhuma chave salva"));
        m_status_limitless->setStyleSheet(
            QString("color: %1; font-size: 12px;").arg(tema::subTexto()));
        QMessageBox::information(this, tr("Removida"), tr("Chave removida com sucesso."));
    }
}

} // namespace apresentacao
```

- [ ] **Step 5: Build + run os 2 testes do diálogo**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict -R aparencia -V`
Expected: 2 testes PASS.

- [ ] **Step 6: Run a suíte inteira**

Run: `ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos PASS.

- [ ] **Step 7: Commit**

```bash
git add src/apresentacao/dialogos/dialogo_configuracoes.h \
        src/apresentacao/dialogos/dialogo_configuracoes.cpp \
        tests/test_dialogo_configuracoes_aparencia.cpp \
        tests/CMakeLists.txt
git commit -m "$(cat <<'EOF'
feat(config): F32 — grupo Aparência no DialogoConfiguracoes

Adiciona QGroupBox "Aparência" com 3 QRadioButton (Claro/Escuro/Automático)
sincronizados via tema::notificador().modoMudou. Refatora layout em
configurarLayout() + retranslateUi() (affordance A2 para F31), todas as strings
em tr() com contexto explícito (A1), objectNames padronizados (B1),
changeEvent(LanguageChange) chama retranslateUi.

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 11: Sincronização do `#themeBtn` com o `Notificador`

**Files:**
- Modify: `src/apresentacao/janelas/janela_principal.cpp`

- [ ] **Step 1: Conectar Notificador no construtor da janela**

Em `src/apresentacao/janelas/janela_principal.cpp`, no topo, adicionar:

```cpp
#include "apresentacao/tema/notificador.h"
```

Localizar a função onde `m_btn_tema` é criado (em torno da linha 274 do `configurarHeader` ou similar). **Após** o `connect(m_btn_tema, &QToolButton::clicked, this, &JanelaPrincipal::ciclarTema);`, adicionar:

```cpp
    // F32: ouvir mudanças vindas do DialogoConfiguracoes para manter o ícone sincronizado.
    connect(&tema::notificador(), &tema::Notificador::modoMudou,
            this, [this](tema::ModoTema) { atualizarBotaoTema(); });
```

- [ ] **Step 2: Build + run a suíte inteira**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos PASS.

- [ ] **Step 3: Smoke manual**

Run: `./build_cxx23_strict/src/main/PokemonTCGViewer &`
Verificar:
- Abrir Configurações → grupo Aparência aparece com radio do modo atual marcado.
- Clicar em "Escuro" no diálogo → tema muda imediatamente, ícone do `#themeBtn` no header também muda para lua.
- Fechar diálogo. Clicar no `#themeBtn` para ciclar Auto/Claro/Escuro → reabrir Configurações → radio reflete o modo atual.
- Fechar app, reabrir → último modo escolhido persiste (verifica QSettings).

- [ ] **Step 4: Commit**

```bash
git add src/apresentacao/janelas/janela_principal.cpp
git commit -m "$(cat <<'EOF'
feat(janela): F32 — sincronizar #themeBtn com tema::notificador

O ícone do header agora se atualiza quando o modo é alterado via DialogoConfiguracoes
(ou qualquer outro consumidor futuro do Notificador).

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Task 12: Documentação, licenças e fechamento

**Files:**
- Create: `LICENSES/breeze-icons-LGPL-3.0.txt`
- Modify: `src/apresentacao/tema/tema.cpp` (comentário B5)
- Modify: `README.md`
- Modify: `TESTES.md`
- Modify: `TODO.md`

- [ ] **Step 1: Adicionar comentário B5 ao topo de `tema.cpp`**

Em `src/apresentacao/tema/tema.cpp`, **antes** do `namespace tema {` (após os includes), adicionar:

```cpp
// =============================================================================
// Widgets a EVITAR para QPropertyAnimation/QGraphicsEffect (F32.1):
//   - QTableWidget e suas células — viewport custom; opacity efeitos quebram
//     pintura de selection/alternada
//   - QScrollArea durante scroll ativo — efeitos causam re-pintura ineficiente
//   - QPlainTextEdit/QTextEdit — re-layout caro em mudança de opacity
// Animáveis seguros: QPushButton, QToolButton, QLabel, QFrame, QMenu.
// =============================================================================
```

- [ ] **Step 2: Criar `LICENSES/breeze-icons-LGPL-3.0.txt`**

Arquivo `LICENSES/breeze-icons-LGPL-3.0.txt`:

```
PokemonTCGViewer inclui SVGs de indicators (radio, check, arrow, close) sob a
licença LGPL-3.0 do projeto KDE breeze-icons.

Origem: https://invent.kde.org/frameworks/breeze-icons
Autor: KDE Visual Design Group
Licença: GNU Lesser General Public License v3.0

Texto da LGPL-3.0 disponível em: https://www.gnu.org/licenses/lgpl-3.0.html

Os SVGs em resources/temas/svgs/ deste projeto são inspirados no estilo Breeze
e funcionalmente equivalentes aos indicators do conjunto KDE breeze-icons.
Cores fixas (#3DAEE9 para acento, #7F8C8D para neutro) seguem a paleta Breeze.

Modificações realizadas: redesenho geométrico simplificado dos primitivos
(círculos, retângulos arredondados, paths de seta) mantendo a linguagem visual
Breeze.
```

- [ ] **Step 3: Adicionar bloco "Créditos" ao `README.md`**

Em `README.md`, **antes** da última seção (ou no fim do arquivo, antes de qualquer footer existente), adicionar:

```markdown
## Créditos

- Indicators visuais (`resources/temas/svgs/*.svg`) inspirados no projeto KDE
  [breeze-icons](https://invent.kde.org/frameworks/breeze-icons) — LGPL-3.0
  (ver `LICENSES/breeze-icons-LGPL-3.0.txt`).
- Fonte tipográfica: [Inter](https://rsms.me/inter/) — SIL Open Font License 1.1.
```

- [ ] **Step 4: Adicionar bloco T13 ao `TESTES.md`**

Em `TESTES.md`, na lista de testes manuais (T-series), adicionar:

```markdown
### T13 — Smoke test do tema Breeze (F32)

Roteiro:

1. Abrir o app em distro Linux **não-KDE** (Fedora GNOME / Ubuntu padrão):
   conferir que o QSS Breeze está aplicado e a identidade visual mudou
   claramente em relação ao Fusion puro.
2. Trocar para modo **Escuro** pelo `#themeBtn` do header → abrir
   `Configurações` → o radio "Escuro" no grupo Aparência deve estar marcado.
3. Trocar para **Claro** pelo radio do diálogo → fechar diálogo → o ícone do
   `#themeBtn` no header deve estar com o sol.
4. Setar **Automático**, mudar o tema do SO (alternar light/dark nas settings
   do desktop) → as cores do app acompanham sem precisar reabrir.
5. Fechar app, reabrir → último modo escolhido persiste (validação do
   `QSettings`).
6. Conferir todos os widgets críticos com indicators novos:
   - Chips de filtro na `AbaPesquisa` (EX/Mega/GX/V/Single)
   - Radios em popovers de quantidade no `AbaDeckbuilder`
   - Scrollbars em `GridCartas` e `AbaDecks`
   - Tabela e cabeçalho do `AbaDecks` (alternate-row e ::section)
   - Dropdowns do Deckbuilder (Combobox de tamanho-alvo)
   - Splash de busca (preserva look semi-transparente)
   - Menu "Exportar ▾" do PDF do deck
7. Validar contraste mínimo WCAG AA nos pares texto/fundo nos modos Claro e
   Escuro com extensão "Color Contrast Analyzer" sobre screenshots.

Aprovado se: todos os passos visualmente corretos, sem warnings em stderr,
QSettings `~/.config/ptcgviewer/PokemonTCGViewer.conf` contém
`[Aparencia] modo=auto|claro|escuro`.
```

- [ ] **Step 5: Build final + suíte completa**

Run: `cmake --build build_cxx23_strict -j && ctest --test-dir build_cxx23_strict --output-on-failure`
Expected: todos PASS, 0 warnings.

- [ ] **Step 6: Smoke test manual completo (executar T13 acima)**

Aprovação: cada um dos 7 passos do T13 deve passar visualmente. Se algum widget aparecer quebrado, **NÃO** marcar como concluído — abrir item BUG no TODO.md e corrigir antes.

- [ ] **Step 7: Atualizar `TODO.md`: F32 → ✅ Concluído**

Em `TODO.md`, na linha do F32, trocar:
```
| F32 | FUNC | Incorporar tema **Breeze Dark/Light** ao app — ... | Média | — | Média | ⏳ Pendente | — |
```
Por:
```
| F32 | FUNC | Incorporar tema **Breeze Dark/Light** ao app — ... | Média | — | Média | ✅ Concluído | ✓ |
```

(Manter o restante da descrição igual.)

- [ ] **Step 8: Commit final**

```bash
git add src/apresentacao/tema/tema.cpp \
        LICENSES/breeze-icons-LGPL-3.0.txt \
        README.md TESTES.md TODO.md
git commit -m "$(cat <<'EOF'
docs(F32): tema Breeze concluído — créditos, smoke test T13, comentário B5

- LICENSES/breeze-icons-LGPL-3.0.txt + nota de créditos no README
- Comentário B5 em tema.cpp listando widgets a evitar para QGraphicsEffect (F32.1)
- TESTES.md: novo bloco T13 (smoke test manual do tema Breeze)
- TODO.md: F32 marcado como ✅ Concluído

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
EOF
)"
```

---

## Self-review — checklist do plano contra o spec

Coverage por seção do spec:

| Spec § | Coberto por | OK? |
|---|---|---|
| Portar QSS para template | Tasks 6, 7, 8 | ✓ |
| SVGs Breeze embutidos | Task 9 | ✓ |
| Focus halo Breeze | Task 6 (linha `:focus { border:2px solid @FOCUS_HALO@; }`) | ✓ |
| Hover suave global | Task 6 (`@HOVER@` em todos `:hover`) | ✓ |
| Grupo Aparência no DialogoConfiguracoes | Task 10 | ✓ |
| `#themeBtn` mantido + sincronizado | Task 11 | ✓ |
| Persistência via QSettings | Task 5 | ✓ |
| Sincronização via Notificador | Tasks 4, 10 (slot do dlg), 11 (slot do header) | ✓ |
| Tokens novos (`hover`, `alternada`, `focusHalo`) | Task 2 | ✓ |
| Suíte unitária T1–T10 | Tasks 2, 3, 4, 5, 7, 10 | ✓ |
| Smoke T13 em TESTES.md | Task 12 | ✓ |
| Affordance A1 (tr+contexto) | Task 10 | ✓ |
| Affordance A2 (retranslateUi) | Task 10 | ✓ |
| Affordance A3 (sem texto em tema) | Implícito em todo o plano | ✓ |
| Affordance A4 (chaves_settings.h) | Task 1 | ✓ |
| Affordance B1 (objectName) | Task 10 | ✓ |
| Affordance B2 (overloads QColor) | Task 3 | ✓ |
| Affordance B3 (`animacoes/` reservado) | Task 1 | ✓ |
| Affordance B4 (sem setStyleSheet local) | Mantida em Task 10 (apenas setStyleSheet inicial via tokens, sem `:hover`/`:pressed`) | ✓ |
| Affordance B5 (comentário) | Task 12 | ✓ |
| `qFatal` se template ausente | Task 7 | ✓ |
| `qWarning` se SVG ausente | **Não implementado explicitamente** — Qt já degrada gracefully sem nosso código. Não-bloqueante. Aceito como gap consciente. | △ |
| Conformidade CONTRACT.md §13.1 (cores via tema) | Tasks 2, 7, 10 (single setStyleSheet em dialogo usa tema::positivo()) | ✓ |
| Funções ≤40 linhas (C3) | `aplicar` em Task 5, `substituirTokens` em Task 7 — ambas <40 linhas. ✓ | ✓ |

Gaps conscientes:
- `qWarning` para SVG ausente não é implementado (gap em relação ao spec). Justificativa: requer enumerar SVGs em código C++ além do .qrc, dobra a manutenção. Qt já degrada gracefully. Se virar problema operacional, abrir BUG separado.

Tipos/assinaturas: consistentes — `tema::ModoTema`, `tema::Notificador`, `tema::definirModo(ModoTema)`, `tema::notificador()` aparecem com mesma assinatura em todas as tasks.

Placeholders: nenhum "TBD"/"TODO" no plano.

---

## Execution Handoff

**Plan complete and saved to `docs/superpowers/plans/2026-04-25-f32-tema-breeze.md`. Two execution options:**

**1. Subagent-Driven (recommended)** — I dispatch a fresh subagent per task, review between tasks, fast iteration

**2. Inline Execution** — Execute tasks in this session using executing-plans, batch execution with checkpoints

**Which approach?**
