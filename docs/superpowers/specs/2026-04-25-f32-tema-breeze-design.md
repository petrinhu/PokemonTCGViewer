# F32 — Tema Breeze embutido

**Data**: 2026-04-25
**Tipo**: FUNC
**Prioridade**: Média
**Pré-requisito**: nenhum
**Dificuldade**: Média
**Status**: Aprovado para implementação

## Motivação

O usuário relata que a aparência atual do app é **genérica, sem personalidade nem identidade visual**. A causa raiz é arquitetural: o app usa `QStyleFactory::create("Fusion")` (style neutro do Qt) sobre uma camada de QSS caseiro montado em strings C++ dentro de `tema.cpp`. A "paleta Breeze" hoje é só um conjunto de hexes hardcoded — o **comportamento visual** (forma de radio/checkbox, sombras, focus halo, transições, scrollbars) é o do Fusion cru, que parece datado e impessoal.

A identidade real do Breeze do KDE vem de uma classe `BreezeStyle : public QCommonStyle` (~30k linhas C++) distribuída no pacote `qt6-style-breeze`. O F32 explicitamente proíbe depender desse pacote (`QStyleFactory::create("Breeze")`) ou do Kvantum, pois o app precisa rodar idêntico em Windows/macOS/distros não-KDE (pré-requisito do F33 — release multi-plataforma).

A estratégia escolhida (caminho C dos brainstorms) é um **look-alike Breeze** entregue 100% via QSS rico + SVGs Breeze embutidos via QResource — sem importar o `BreezeStyle` C++ para dentro do projeto. Cobre cerca de 80% da identidade visual Breeze e é multiplataforma.

## Escopo

### Dentro do escopo

- Portar o QSS hoje montado em `tema.cpp::gerarQss()` para um arquivo template `resources/temas/breeze.qss.in` carregado via QResource em runtime, com substituição de tokens `@ACENTO@`, `@FUNDO@`, etc.
- Embutir ~15 SVGs do KDE breeze-icons (LGPL-3) em `resources/temas/svgs/` para indicators (radio, checkbox, setas, scrollbars, close button, menu indicator).
- Refinar visualmente o QSS: focus halo Breeze (border 2px acento) em inputs, hover suave em todos os botões/menus, raios de borda padronizados, espaçamentos consistentes.
- Adicionar grupo "Aparência" no `DialogoConfiguracoes` com 3 `QRadioButton` (Claro/Escuro/Auto), mantendo também o botão `#themeBtn` na barra de título.
- Persistir a escolha de modo via `QSettings` (chave `Aparencia/modo`).
- Sincronizar header e diálogo via singleton `tema::Notificador` com sinal `modoMudou(ModoTema)`.
- Adicionar tokens `tema::hover()`, `tema::alternada()`, `tema::focusHalo()` para eliminar as cores hoje hardcoded inline em `gerarQss`/`gerarPaleta`.
- Suíte de testes QtTest cobrindo carregamento do template, substituição de tokens, persistência, sincronização e idempotência.
- Roteiro de smoke test manual em `TESTES.md` (novo bloco T13).

### Fora do escopo

- **Sons** (não é tema visual; feature separada caso o usuário queira no futuro).
- **Animações C++ via `QPropertyAnimation`** (rastreadas em F32.1 no `TODO.md` — implementação futura sobre a base do F32).
- **`QGraphicsDropShadowEffect`** em popups/menus para sombras reais (caro, não-trivial; aproximação visual via borda+padding+contraste é suficiente).
- **Vendorizar o `BreezeStyle` do KDE** compilado estático (caminho A dos brainstorms — descartado por custo de manutenção e impacto em F33.3).
- **i18n dos labels novos** ("Aparência"/"Claro"/"Escuro"/"Auto") — strings ficam em `tr()` mas a tradução real é tarefa do F31.

## Arquitetura

### Esqueleto

```
tema::aplicar()                ← chamada uma vez em main, carrega + aplica
tema::definirModo(ModoTema)    ← chamada pelos toggles (header e diálogo)
tema::modoAtual()              ← getter do estado corrente
tema::notificador()            ← singleton QObject com sinal modoMudou(ModoTema)

resources/temas/breeze.qss.in  ← template QSS único com placeholders @TOKENS@
resources/temas/svgs/*.svg     ← assets visuais Breeze
```

A API pública de `tema::*` é **mantida idêntica** à atual — todos os call sites em `apresentacao/` continuam funcionando sem mudança. A diferença está totalmente encapsulada em `tema.cpp`.

### Componentes

#### Novos arquivos

- `resources/temas/breeze.qss.in` — template QSS com placeholders, ~250-300 linhas.
- `resources/temas/svgs/`:
  - `radio-on.svg`, `radio-off.svg`
  - `check-on.svg`, `check-off.svg`, `check-tri.svg`
  - `arrow-down.svg`, `arrow-up.svg`, `arrow-left.svg`, `arrow-right.svg`
  - `close.svg` (tab close button)
  - `scrollbar-handle-v.svg`, `scrollbar-handle-h.svg`
  - `menu-indicator.svg`
- `src/apresentacao/tema/notificador.h` — declara `class Notificador : public QObject` com macro `Q_OBJECT` e sinal `void modoMudou(ModoTema)`.
- `src/apresentacao/tema/notificador.cpp` — implementação trivial (singleton via função-estática).
- `LICENSES/breeze-icons-LGPL-3.0.txt` — texto da licença + créditos a KDE/breeze-icons.

#### Arquivos modificados

- `resources/recursos.qrc` — adicionar `<qresource prefix="/temas">` com o template e os SVGs.
- `src/apresentacao/tema/tema.h` — declarar tokens novos (`hover`, `alternada`, `focusHalo`) e função `Notificador& notificador()`. API existente intacta.
- `src/apresentacao/tema/tema.cpp` — remover ~150 linhas de QSS inline; adicionar `carregarTemplate()` e `substituirTokens()`; inicializar `g_modo` a partir de `QSettings`; emitir `modoMudou` em `definirModo()`.
- `src/apresentacao/tema/CMakeLists.txt` — incluir `notificador.cpp`.
- `src/apresentacao/dialogos/dialogo_configuracoes.h/cpp` — adicionar `QGroupBox "Aparência"` com 3 `QRadioButton` em `QButtonGroup`.
- `src/apresentacao/janela_principal.cpp` — conectar slot do `#themeBtn` ao sinal `notificador().modoMudou` para sincronizar com o diálogo.
- `README.md` — adicionar nota de créditos breve a KDE/breeze-icons (LGPL-3).

### Tokens substituídos em runtime

`tema::aplicar()` faz `QString::replace()` para cada token — ordem irrelevante, todos são strings disjuntas:

```
@FONTE@ @TEXTO@ @SUBTEXTO@ @FUNDO@ @SUPERFICIE@ @ALTERNADA@
@BORDA@ @ACENTO@ @ACENTO_HOVER@ @ACENTO_PRESSED@ @HOVER@
@POSITIVO@ @NEGATIVO@ @NEGATIVO_HOVER@ @NEGATIVO_PRESSED@
@AVISO@ @BRANCO@ @FOCUS_HALO@
```

Cada token mapeia para o valor retornado pelo getter correspondente em `tema::*`, que já alterna entre paleta clara e escura conforme `g_modo`.

### Estrutura interna do `breeze.qss.in`

Cada bloco é uma seção com cabeçalho-comentário:

```
/* === Reset global === */          QWidget, QMainWindow, QDialog, fonte
/* === Tipografia === */            #titulo, #subtitulo, #erro, QLabel
/* === Containers === */            #surface, #separador, QGroupBox, QScrollArea
/* === Menus === */                 QMenuBar, QMenu, ::item/separator/indicator
/* === Botões === */                QPushButton + #primary/#danger/#chip/#reload
/* === ToolButtons === */           QToolButton + #themeBtn/#novaAba
/* === Inputs === */                QLineEdit/SpinBox/ComboBox/DateEdit/CheckBox/RadioButton
                                    → ::indicator usa SVGs check-*/radio-*
                                    → ComboBox::down-arrow usa arrow-down.svg
                                    → SpinBox::up/down-arrow usa arrow-*.svg
                                    → focus halo: border 2px @ACENTO@
/* === Tabelas e abas === */        QTableWidget, QHeaderView, QTabWidget, QTabBar
                                    → TabBar::close-button usa close.svg
/* === Scrollbars === */            QScrollBar:vertical/horizontal
                                    → handle/setas com SVGs Breeze
                                    → 8px de largura fixa
/* === Tooltips e diálogos === */   QToolTip, QDialogButtonBox QPushButton
/* === Splash de busca === */       #splashSearch (preserva look atual)
```

## Data flow

### Boot

1. `main.cpp` chama `tema::aplicar()` uma vez.
2. `aplicar()` lê `QSettings("PokemonTCGViewer","PokemonTCGViewer").value("Aparencia/modo","auto")` → `ModoTema`.
3. Define `g_modo` com o valor lido.
4. `QApplication::setStyle(new SemFocusStyle(QStyleFactory::create("Fusion")))` — Fusion continua sendo o style base; o look Breeze vem 100% do QSS+SVGs+QPalette.
5. Carrega fontes Inter via `QFontDatabase`.
6. `QApplication::setPalette(gerarPaleta())`.
7. `qApp->setStyleSheet(carregarTemplate() + substituirTokens(g_modo))`.
8. Conecta `QStyleHints::colorSchemeChanged` → re-aplica paleta+QSS se `g_modo == Auto`.

### Troca de modo

```
botão #themeBtn ─┐
                 ├──→ tema::definirModo(novoModo)
radio "Aparência" ─┘
                          │
                          ├─ g_modo = novoModo
                          ├─ QSettings.setValue("Aparencia/modo", "auto"|"claro"|"escuro")
                          ├─ QApplication::setPalette(gerarPaleta())
                          ├─ qApp->setStyleSheet(...)
                          └─ tema::notificador().emit modoMudou(novoModo)
                                          │
                                          ├──→ #themeBtn slot atualiza ícone
                                          └──→ DialogoConfiguracoes slot atualiza radio.checked
```

**Idempotência**: se `definirModo()` é chamada com o modo já corrente, ela retorna cedo (sem reaplicar QSS, sem emitir sinal). Necessário para evitar loop de feedback header ↔ diálogo.

**Sincronização**: ao receber `modoMudou`, os slots dos toggles **só atualizam o estado visual do widget** (ícone/checked) — não chamam `definirModo` de volta. Combinado com a idempotência acima, o fluxo é estável.

### Modo Auto + mudança de tema do SO

`QStyleHints::colorSchemeChanged` dispara → se `g_modo == Auto`:
- `QApplication::setPalette(gerarPaleta())`
- `qApp->setStyleSheet(carregarTemplate() + substituirTokens(g_modo))`
- **Não emite `modoMudou`** — o modo nominal não mudou, só a renderização.

## Persistência

- Backend: `QSettings` no formato padrão (Linux: `~/.config/PokemonTCGViewer/PokemonTCGViewer.conf`).
- Chave: `Aparencia/modo`.
- Valores aceitos: `"auto"`, `"claro"`, `"escuro"`.
- Default quando ausente: `"auto"` (comportamento atual preservado).
- Migração: nenhuma. Sem código de upgrade — `value(key, default)` cobre o caso de chave nova.

## Error handling

| Falha | Tratamento |
|---|---|
| `QFile(":/temas/breeze.qss.in").open()` falha (recurso ausente/corrompido) | `qFatal()` — sem tema o app fica ilegível. É erro de build/empacotamento que precisa aparecer alto. |
| SVG ausente em `:/temas/svgs/X.svg` | Qt já degrada gracefully (pseudo-elemento renderiza sem ícone). `qWarning()` no boot listando SVGs faltantes. Não bloqueante. |
| `QSettings` retorna string fora de `{"auto","claro","escuro"}` (config corrompido) | Cai em `"auto"` silenciosamente (default já no `value()`). |
| Token `@X@` não substituído | Aparece literal no QSS — Qt ignora regras inválidas e loga warning. Mitigado pelo teste T2/T3 (regex /@[A-Z_]+@/ deve dar 0 matches no resultado). |
| `colorSchemeChanged` dispara antes de `aplicar()` | Slot lambda checa `qApp->styleSheet().isEmpty()` e ignora. Defensivo. |

## Testes

### Suíte unitária QtTest

Novo arquivo `tests/apresentacao/teste_tema.cpp`:

- **T1** `carregarTemplate_resourceExiste_retornaConteudoNaoVazio`
- **T2** `substituirTokens_modoClaro_substituiTodosOsTokens` — regex `/@[A-Z_]+@/` retorna 0 matches no resultado.
- **T3** `substituirTokens_modoEscuro_substituiTodosOsTokens` — idem para escuro.
- **T4** `definirModo_modoEscuro_persisteEmQSettings`
- **T5** `aplicar_lendoQSettings_restauraModoSalvo`
- **T6** `notificador_definirModo_emiteSinalUmaVez` — `QSignalSpy.count() == 1`.
- **T7** `notificador_setarMesmoModo_naoReemite` — idempotência, `QSignalSpy.count() == 0`.
- **T8** `paleta_modoEscuro_temWindowEscuro` — `pal.color(Window).lightness() < 128`.

Novo arquivo `tests/apresentacao/teste_dialogo_configuracoes.cpp` (ou extensão do existente):

- **T9** `dialogoConfig_aberturaModoEscuro_radioEscuroChecked`
- **T10** `dialogoConfig_clickRadioClaro_aplicaTemaImediatamente` — `QSignalSpy(notificador, modoMudou)`, `QTest::mouseClick` no radio Claro, `spy.count() == 1`, último argumento `== ModoTema::Claro`.

### Smoke test manual (novo bloco T13 em TESTES.md)

1. Abrir app em distro Linux **não-KDE** (Fedora GNOME / Ubuntu): conferir que o QSS Breeze está aplicado e a identidade visual mudou claramente.
2. Trocar para modo Escuro pelo header → diálogo deve refletir o radio Escuro.
3. Trocar para Claro pelo diálogo → header deve refletir o ícone do sol.
4. Setar Auto, mudar tema do SO → cores acompanham sem reabrir o app.
5. Fechar e reabrir o app → último modo escolhido persiste.
6. Conferir todos os widgets críticos: chips de filtro, radios em popovers, scrollbars, tabela do `AbaDecks`, popovers de quantidade, dropdowns do `Deckbuilder`, splash de busca, menu de "Exportar ▾" do PDF.
7. Validar contraste mínimo WCAG AA nos pares (texto/fundo) — extensão "Color Contrast Analyzer" em screenshots.

## Conformidade com CONTRACT.md

- **§5.3 (4 camadas)**: `apresentacao/tema/` permanece em `apresentacao/`; QResource é interno ao app, sem dependência de `infraestrutura/`. `Notificador` vive em `apresentacao/tema/`. Sem violação.
- **§7.4 e §13.1 (cores hardcoded proibidas fora de `tema.cpp`)**: reforçado — todas as cores hoje inline em `gerarQss`/`gerarPaleta` são extraídas para getters (`hover()`, `alternada()`, `focusHalo()`).
- **§4.3 (interface ≤5 métodos)**: não aplicável — `tema::*` é namespace funcional, não interface.
- **Funções ≤40 linhas (C3)**: `aplicar()` deve ficar abaixo do limite mesmo com a nova lógica de QSettings + carregamento de template (operações curtas). `substituirTokens()` é ~20 linhas (uma chamada `replace()` por token).
- **`setStyleSheet` apenas via `tema::*` central**: mantido — o único `qApp->setStyleSheet` continua dentro de `tema.cpp`.

## Affordances para F31 (i18n) e F32.1 (animações)

Mudanças deliberadas no código do F32 que tornam barato implementar F31 e F32.1 depois — sem antecipar nenhum dos dois e sem complicar o F32 atual.

### Para F31 (i18n)

**A1. Toda string de UI nova já em `tr()` com contexto explícito.**
Os labels novos no `DialogoConfiguracoes` ("Aparência", "Claro", "Escuro", "Auto", e quaisquer tooltips) entram via:

```cpp
auto* lblTitulo = new QLabel(tr("Aparência"), this);
auto* radioClaro = new QRadioButton(tr("Claro", "tema: forçar Light"), this);
auto* radioEscuro = new QRadioButton(tr("Escuro", "tema: forçar Dark"), this);
auto* radioAuto  = new QRadioButton(tr("Automático", "tema: seguir SO"), this);
```

O 2º argumento de `tr()` é contexto para o tradutor — explica qual "Claro" é esse (cor? brilho? timbre?). Custo zero hoje, evita ambiguidade no `.ts` quando F31 entrar.

**A2. `retranslateUi()` separado do `configurarLayout()`.**
Hoje `DialogoConfiguracoes::configurarLayout()` mistura criação de widgets com texto. Separar em duas funções:

```cpp
void DialogoConfiguracoes::configurarLayout() {
    // cria widgets, layouts, conexões — sem texto visível
    m_lbl_aparencia = new QLabel(this);
    m_radio_claro = new QRadioButton(this);
    // ...
    retranslateUi();
}

void DialogoConfiguracoes::retranslateUi() {
    m_lbl_aparencia->setText(tr("Aparência"));
    m_radio_claro->setText(tr("Claro", "tema: forçar Light"));
    // ...
    setWindowTitle(tr("Configurações"));
}
```

E sobrescrever `changeEvent()`:

```cpp
void DialogoConfiguracoes::changeEvent(QEvent* e) {
    if (e->type() == QEvent::LanguageChange) retranslateUi();
    QDialog::changeEvent(e);
}
```

Quando F31 chamar `QApplication::installTranslator(...)`, o diálogo já se atualiza sem reabrir. **Aplicar esse padrão apenas no diálogo modificado pelo F32** — não refatorar os outros widgets agora (escopo de F31).

**A3. Não ter texto hardcoded em `tema.cpp`.**
`qWarning`/`qFatal` ficam em inglês fixo (são logs, não traduzíveis). Nenhuma `QMessageBox` ou label será criado dentro de `tema.cpp` — toda string visível continua em widgets de `apresentacao/`.

**A4. Constantes de chave `QSettings` em um header dedicado.**
Quando F31 entrar, ele vai precisar de uma chave própria (`Idioma/locale`). Já criar `src/apresentacao/configuracoes/chaves_settings.h`:

```cpp
namespace cfg {
    inline constexpr auto kAparenciaModo = "Aparencia/modo";
    // F31 adicionará: inline constexpr auto kIdiomaLocale = "Idioma/locale";
}
```

Centraliza chaves de QSettings em um lugar — F31 acrescenta uma linha.

### Para F32.1 (animações)

**B1. `objectName` consistente em todos widgets animáveis.**
Hoje já existe em `#primary`, `#danger`, `#chip`, `#reload`, `#themeBtn`, `#novaAba`. Padronizar nos widgets novos do F32:

```cpp
m_radio_claro->setObjectName("aparenciaRadio");
m_radio_escuro->setObjectName("aparenciaRadio");
m_radio_auto->setObjectName("aparenciaRadio");
```

`QPropertyAnimation` em F32.1 pode varrer `findChildren<QWidget*>("aparenciaRadio")` e aplicar o efeito sem refatoração.

**B2. Getters de cor disponíveis também como `QColor`.**
`QPropertyAnimation` interpola `QColor`, não `QString`. Adicionar overload em `tema.h`:

```cpp
// Getters atuais permanecem (string para QSS):
QString acento();
// Novos overloads (objeto para animação):
QColor acentoCor();
QColor hoverCor();
QColor superficieCor();
// ... um por token que F32.1 vai animar
```

Custo no F32: ~10 linhas de wrappers `return QColor(acento());`. Evita F32.1 ter que parsear strings hex em runtime.

**B3. Reservar `src/apresentacao/animacoes/` (vazio).**
Criar o diretório com um `.gitkeep` e um `CMakeLists.txt` vazio (ou já listado no parent CMake como subdir comentado). F32.1 popula com `animacao_hover.h/cpp` sem precisar mexer em estrutura de build.

**B4. Não usar `setStyleSheet` por widget para hover/pressed.**
Manter rigorosamente a regra: estados visuais (`:hover`, `:pressed`, `:focus`, `:checked`) só no QSS global do template. Widgets que sobrescrevem stylesheet local impedem `QPropertyAnimation` de interpolar (`setStyleSheet` em runtime invalida o cache do QStyleSheetStyle a cada chamada — anima travado).

Auditar no F32: se aparecer algum `widget->setStyleSheet("...")` chamado em código de UI durante a refatoração, marcar como bug e mover para o template/QSS global.

**B5. Documentar widgets com `QGraphicsEffect` proibido.**
Alguns widgets Qt têm interação ruim com `QGraphicsEffect` (`QTableWidget` com viewport custom, `QScrollArea` com viewport rolando, qualquer widget com `QOpenGLWidget` filho). F32.1 vai querer saber de antemão. Adicionar comentário no topo de `tema.cpp`:

```cpp
// Widgets evitar para QPropertyAnimation/QGraphicsEffect (F32.1):
//   - QTableWidget e suas células (viewport custom)
//   - QScrollArea durante scroll ativo
//   - QPlainTextEdit/QTextEdit (re-layout caro)
```

### Resumo do delta de custo no F32

| Affordance | Linhas extras | Tempo extra estimado |
|---|---|---|
| A1 (tr+contexto)         | ~8           | 1 min  |
| A2 (retranslateUi)       | ~30          | 5 min  |
| A3 (sem texto em tema)   | 0 (rule-only)| 0      |
| A4 (chaves_settings.h)   | ~10          | 2 min  |
| B1 (objectName)          | ~3           | 1 min  |
| B2 (getters QColor)      | ~25          | 5 min  |
| B3 (dir reservado)       | ~3 + .gitkeep| 1 min  |
| B4 (regra QSS global)    | 0 (rule-only)| auditoria implícita no PR |
| B5 (comentário evitar)   | ~5           | 1 min  |
| **Total**                | **~85 linhas**| **~15 min** |

Em troca, **F31 economiza ~2h** (não precisa refatorar `DialogoConfiguracoes` para retranslateUi, não precisa varrer strings sem contexto) e **F32.1 economiza ~3h** (não precisa parsear cores, não precisa caçar setStyleSheet locais, estrutura pronta).

ROI ≈ 20× — vale.

## Riscos e mitigações

| Risco | Mitigação |
|---|---|
| QSS substituído quebra visualmente algum widget que hoje funciona "por acidente" | Smoke test manual (passo 6 do T13) cobre os widgets críticos antes de marcar concluído. |
| SVGs Breeze importados com licença incompatível | Conferir LGPL-3 antes de embutir; arquivo `LICENSES/breeze-icons-LGPL-3.0.txt` documenta. |
| `QStyleHints::colorSchemeChanged` se comporta diferente em Windows/macOS | Já era usado antes do F32 sem problemas reportados. Auto continua funcionando como hoje no Linux; eventuais ajustes Win/macOS ficam para F33. |
| Performance de `setStyleSheet` em troca de modo | Re-aplicar QSS em troca de tema é instantâneo na escala do app (poucas dezenas de widgets visíveis). Não otimizar prematuramente. |
| Conflito com Inter font-loading se QSS define `font-family` antes da fonte ser carregada | Ordem em `aplicar()` garante que fontes são adicionadas (passo 5) antes do `setStyleSheet` (passo 7). |

## Próximos passos após implementação

- Atualizar `TODO.md`: marcar F32 como ✅ Concluído.
- F32.1 (animações `QPropertyAnimation`) fica disponível como item futuro de polish.
- F31 (i18n) reutilizará os mesmos `tr()` colocados nos labels novos do diálogo.
