# F30 + F30.1 — Help interativo com tree-view, trilhas Infantil/Adulto e conteúdo completo

**Data**: 2026-04-26
**Tipo**: FUNC
**Prioridade**: Média
**Pré-requisito**: F30.0 (DialogoAjuda básico — concluído)
**Dificuldade**: Média
**Status**: Aprovado para implementação

## Motivação

O `DialogoAjuda` entregue em F30.0 é um placeholder mínimo: `QTabWidget` com 2 abas (`Regras de Jogo`, `Montar Deck`) carregando ~136 linhas de HTML embutido. Cobre apenas duas seções genéricas, com linguagem única (intermediária — nem totalmente acessível para crianças, nem totalmente formal para usuários experientes), e sem referência a nenhuma feature do app (Pesquisa, Deckbuilder, Sinergia, Importação, Configurações, Atalhos).

A spec original do F30 prometia **duas trilhas paralelas** — Infantil (linguagem simples, ícones, exemplos com Pokémon famosos, voltada a 6+ anos) e Adulto (terminologia TCG completa, fluxos detalhados, atalhos de teclado). A spec do F30.1 amplia o escopo de conteúdo para abarcar regras completas de TCG, todas as features do app, configurações e atalhos.

O usuário também solicitou **placeholders para Pokémon VGC** (Video Game Championships) — uma área separada de TCG, ainda não implementada no app, mas presente no ícone (`TCG · VGC`) e prevista para versões futuras. O help precisa antecipar esse espaço com nós marcados como "em desenvolvimento".

A arquitetura precisa servir simultaneamente F30 (trilhas) e F30.1 (conteúdo completo), e deixar pronto o terreno para F31 (i18n) sem custo prematuro.

## Escopo

### Dentro do escopo

- **Substituição completa** do `DialogoAjuda` existente (50 linhas, QTabWidget) por uma nova versão com `QSplitter` horizontal + `QTreeWidget` (sidebar) + `QTextBrowser` (área de conteúdo) + toolbar com toggle Infantil/Adulto e busca por título.
- **Modelo de dados desacoplado** (`apresentacao/widgets/modelo_ajuda.{h,cpp}`) que parseia um único arquivo JSON embutido via QResource, exponha a árvore como `QVector<NoAjuda>` e devolva HTML por par `(id, modo)`. Sem dependência de Qt Widgets — testável headless.
- **Árvore de ~34 nós** cobrindo: Boas-vindas (1), Regras de Jogo (1 raiz + 10 sub-nós), Pesquisar (1 + 3), Aba Carta (1), Decks (1 + 7), Pokémon VGC (1 + 5 sub-nós **placeholder**), Configurações (1), Atalhos (1), Créditos (1).
- **Toggle Infantil/Adulto** (`QRadioButton` na toolbar) que troca o HTML do nó atual e oculta nós marcados como `adulto_only` (ex.: Lucene avançado, Score de Sinergia).
- **Persistência via `QSettings`** das chaves `Ajuda/modo` (`"infantil"`/`"adulto"`, default `"adulto"`) e `Ajuda/no_atual` (id do nó selecionado, default `"boas_vindas"`).
- **Busca por título** (`QLineEdit` na toolbar) que filtra a árvore in-place ocultando nós cujo título não case-insensitive-match.
- **Placeholder padrão** para nós marcados `placeholder: true` (todos os 5 nós VGC + base preparada para futuros nós de funcionalidades não-implementadas) — HTML genérico "Conteúdo em desenvolvimento — disponível em versões futuras".
- **Suíte de testes QtTest** cobrindo: parser do JSON, filtragem `adulto_only`, busca por título, comportamento de placeholder, persistência QSettings round-trip, troca de modo recarregando HTML.
- **Migração de conteúdo F30.0**: os HTMLs `regras_jogo.html` e `montar_deck.html` viram seções da trilha Adulto no novo JSON; arquivos antigos ficam removidos do `.qrc`.

### Fora do escopo

- **Busca full-text dentro do HTML** (só busca por título de nó). Adicionável depois sem rearranjo arquitetural.
- **Imagens dentro do HTML do help** (texto + emoji apenas — emojis Unicode renderizam em qualquer plataforma).
- **Modo "tour guiado"** (overlay sobre a UI principal indicando onde clicar) — feature separada, não rastreada.
- **Tradução real** dos conteúdos (pt-br fica como único idioma entregue). A arquitetura **prepara** o terreno para F31 (ver seção *Preparação para i18n* abaixo) mas a entrega de conteúdo en-INTL/es-INTL é tarefa do F31.
- **Conteúdo VGC real** — todos os 5 nós VGC ficam placeholder. Conteúdo virá em features F-futuras quando o app expandir para VGC.
- **Atalhos de teclado dentro do help** (ex.: `/` foca a busca, setas navegam pela árvore) — Qt já dá navegação default razoável; nice-to-have não-bloqueante.

## Arquitetura

### Esqueleto

```
DialogoAjuda (QDialog não-modal, F1)
├── ToolBar (Modo: ⦿Infantil ◯Adulto, [busca])
└── QSplitter horizontal
    ├── QTreeWidget (sidebar) ← ModeloAjuda::arvore()
    └── QTextBrowser (conteúdo) ← ModeloAjuda::htmlPara(id, modo)

ModeloAjuda (sem Qt Widgets)
└── QFile(":/help/pt-br/conteudo.json")
    └── QJsonDocument
        └── QVector<NoAjuda> { id, titulo, icone, pai, adulto_only, placeholder, infantil, adulto }
```

API pública minimalista — `DialogoAjuda` não conhece o formato interno do JSON, só consome o `ModeloAjuda`.

### Componentes

#### Novos arquivos

- **`src/apresentacao/widgets/modelo_ajuda.h`** (~50 linhas)
  ```cpp
  namespace apresentacao {

  enum class ModoAjuda { Infantil, Adulto };

  struct NoAjuda {
      QString id;
      QString titulo;
      QString icone;            // emoji ou "" para sem ícone
      QString pai;              // id do nó pai, "" para raiz
      bool adulto_only{false};
      bool placeholder{false};
  };

  class ModeloAjuda {
  public:
      // idioma default "pt-br" — F31 vai passar outros idiomas aqui sem mudar API
      explicit ModeloAjuda(QString idioma = QStringLiteral("pt-br"));

      [[nodiscard]] const QVector<NoAjuda>& arvore() const;
      [[nodiscard]] std::optional<QString> htmlPara(const QString& id, ModoAjuda modo) const;
      [[nodiscard]] bool carregadoOk() const;
      [[nodiscard]] QString erro() const;

  private:
      QString m_idioma;
      QVector<NoAjuda> m_nos;
      QHash<QString, QPair<QString, QString>> m_html;  // id -> (infantil_html, adulto_html)
      bool m_ok{false};
      QString m_erro;
  };

  }  // namespace apresentacao
  ```

- **`src/apresentacao/widgets/modelo_ajuda.cpp`** (~150 linhas) — parser JSON, validação de schema, fallback de erro, geração de HTML placeholder padrão.

- **`resources/help/pt-br/conteudo.json`** — único arquivo de conteúdo (~600-900 linhas com HTML inline escapado). Embutido via QResource sob prefix `/help/pt-br/`. **Estrutura por idioma desde o início**: F31 vai criar `:/help/en-INTL/conteudo.json` e `:/help/es-INTL/conteudo.json` sem mudança de código C++.

#### Arquivos modificados

- **`src/apresentacao/widgets/dialogo_ajuda.{h,cpp}`** — reescrito do zero. ~250 linhas C++ (era 50). Mantém: `setWindowTitle`, `setModal(false)`, atalho F1 (controlado por `JanelaPrincipal`, sem mudança lá). Adiciona: QSplitter, QTreeWidget, QTextBrowser, QToolBar (QRadioButton×2 + QLineEdit busca), persistência QSettings, signal/slot wiring.

- **`src/apresentacao/configuracoes/chaves_settings.h`** — acrescenta `cfg::AJUDA_MODO` (`"Ajuda/modo"`) e `cfg::AJUDA_NO_ATUAL` (`"Ajuda/no_atual"`). Padrão estabelecido em F32.

- **`resources/recursos.qrc`** — remove prefix `/help` antigo (regras_jogo.html, montar_deck.html); adiciona prefix `/help` apontando para `help/pt-br/conteudo.json`.

- **`src/apresentacao/CMakeLists.txt`** — acrescenta `widgets/modelo_ajuda.cpp` à lista de fontes da lib `apresentacao`.

- **`tests/CMakeLists.txt`** — acrescenta dois novos targets: `test_modelo_ajuda` e `test_dialogo_ajuda_v2`.

#### Arquivos removidos

- `resources/help/regras_jogo.html` (conteúdo migrado para o JSON, trilha Adulto, nós em `regras.*`)
- `resources/help/montar_deck.html` (conteúdo migrado para o JSON, trilha Adulto, nós em `decks.*`)

### Schema do JSON

```json
{
  "versao": 1,
  "idioma": "pt-br",
  "nos": [
    {
      "id": "boas_vindas",
      "titulo": "Boas-vindas",
      "icone": "🏠",
      "infantil": "<p>Olá! Aqui você aprende a usar o app...</p>",
      "adulto": "<p>Bem-vindo ao PokemonTCGViewer. Esta é a área de ajuda...</p>"
    },
    {
      "id": "regras",
      "titulo": "Regras de Jogo (TCG)",
      "icone": "📖",
      "infantil": "<p>Como o jogo de cartas funciona — clique nos itens à esquerda.</p>",
      "adulto": "<p>Esta seção cobre as regras oficiais do Pokémon TCG. Selecione um sub-tópico.</p>"
    },
    {
      "id": "regras.comecar",
      "pai": "regras",
      "titulo": "Como começar uma partida",
      "infantil": "<p>...</p>",
      "adulto": "<p>...</p>"
    },
    {
      "id": "vgc",
      "titulo": "Pokémon VGC (em breve)",
      "icone": "🎮",
      "placeholder": true
    },
    {
      "id": "vgc.visao_geral",
      "pai": "vgc",
      "titulo": "Visão geral",
      "icone": "🚧",
      "placeholder": true
    },
    {
      "id": "decks.sinergia",
      "pai": "decks",
      "titulo": "Sinergia (pivots, score)",
      "adulto_only": true,
      "infantil": null,
      "adulto": "<p>...</p>"
    }
  ]
}
```

**Campos obrigatórios**: `id`, `titulo`. **Campos opcionais**: `icone`, `pai` (root se ausente), `adulto_only` (default `false`), `placeholder` (default `false`), `infantil`, `adulto`.

**Regras**:
- Se `placeholder: true` → `infantil`/`adulto` são ignorados; `htmlPara()` devolve sempre o placeholder padrão.
- Se `adulto_only: true` → o nó (e seus descendentes) é filtrado da árvore quando modo=Infantil.
- Se modo=Infantil mas o nó não tem campo `infantil` (ausente ou `null`) → fallback para HTML "Esse tópico só está disponível no Modo Adulto" (com sugestão de trocar).

### Fluxo de dados

1. **Boot do dialog**: `DialogoAjuda` instancia `ModeloAjuda("pt-br")` → parser lê `:/help/pt-br/conteudo.json` → `m_nos` e `m_html` populados.
2. **Construção da árvore**: lê `cfg::AJUDA_MODO` do QSettings → constrói `QTreeWidget` filtrando `adulto_only` se necessário → expande raízes, seleciona nó persistido em `cfg::AJUDA_NO_ATUAL`.
3. **Renderização inicial**: `currentItemChanged` dispara → `htmlPara(id, modo)` → `QTextBrowser::setHtml(...)`.
4. **Troca de modo** (radio button): emite signal interno → reconstrói árvore (oculta/mostra `adulto_only`) → recarrega HTML do nó atual no novo modo → persiste em QSettings.
5. **Busca**: `textChanged(QString)` no QLineEdit → percorre `QTreeWidget::topLevelItemCount` → `setHidden(true/false)` por título lowercased.
6. **Mudança de nó**: `currentItemChanged` → `htmlPara(novo_id, modo)` → setHtml + persiste `cfg::AJUDA_NO_ATUAL`.

### Tratamento de erros

- **JSON ausente** (`QFile::open` falha): `m_ok = false`, `m_erro = "Arquivo de ajuda não encontrado"`. `DialogoAjuda` mostra `QTextBrowser::setPlainText(erro)` no painel direito e árvore vazia. Sem crash.
- **JSON malformado** (`QJsonParseError`): igual ao caso acima, `m_erro` contém a posição do erro (`offset` + descrição).
- **Schema inválido** (id duplicado, pai aponta para id inexistente, campo `id`/`titulo` ausente): `qWarning` com o id problemático; nó é descartado da árvore mas o restante carrega.
- **Nó id em QSettings inválido**: fallback para `"boas_vindas"` (não crasha).
- **HTML ausente** para o modo escolhido (modo=Infantil mas só `adulto` populado): mostra mensagem com link "Trocar para Modo Adulto" — link aciona o radio button.

### Preparação para i18n (F31)

A arquitetura deixa **três pontos de extensão** para F31, com custo zero de implementação agora:

1. **Path do JSON parametrizado por idioma**: `ModeloAjuda(idioma)` aceita argumento (default `"pt-br"`); resource path é `:/help/{idioma}/conteudo.json`. F31 cria `:/help/en-INTL/conteudo.json` e a chamada vira `ModeloAjuda(QSettings().value(cfg::IDIOMA, "pt-br").toString())` sem mudar o resto do código.

2. **Strings de UI em `tr()` desde já**: rótulos dos QRadioButton (`"Infantil"`, `"Adulto"`), placeholder do QLineEdit (`"Buscar tópicos…"`), título do dialog (`"Ajuda — Pokémon TCG Viewer"`), mensagem de erro de carregamento, mensagem de placeholder padrão. Contexto explícito (`tr("Infantil", "modo de leitura do help")`) para desambiguação no Linguist.

3. **Schema do JSON inclui `idioma`** no top-level e o parser valida que bate com o solicitado (mismatch → `qWarning`, mas carrega assim mesmo). F31 vai ler esse campo para detectar carregamento errado.

**Custo agora**: ~5 minutos a mais (passar argumento, embrulhar 6 strings em `tr()`, validar campo `idioma`).
**ROI quando F31 chegar**: zero refactor de código C++ no F30; só adicionar JSONs traduzidos e ler `cfg::IDIOMA` em vez de hardcode `"pt-br"`.

## Estratégia de testes

### Unitários (headless QtTest) — `test_modelo_ajuda`

- `parserJsonValido_carregaTodosOsNos`: JSON com 3 nós → arvore() retorna 3 NoAjuda com campos preenchidos.
- `parserJsonAusente_marcaErro`: passa idioma inexistente → carregadoOk() == false, erro() não vazio.
- `parserJsonMalformado_naoExplode`: JSON sintaticamente quebrado → carregadoOk() == false, sem crash.
- `placeholder_retornaHtmlPadrao`: nó com placeholder=true → htmlPara() retorna string contendo "em desenvolvimento" para ambos os modos.
- `adultoOnlyComModoInfantil_retornaFallback`: nó adulto_only com modo Infantil → htmlPara() retorna mensagem de "trocar para Modo Adulto".
- `idDuplicado_descartaSegundo`: dois nós com mesmo id → arvore() contém só o primeiro, qWarning emitido.
- `paiInexistente_descartaNo`: nó com pai=`"inexistente"` → descartado da árvore.

### Integração (QtTest com widgets) — `test_dialogo_ajuda_v2`

- `boot_carregaArvoreERenderizaNoInicial`: abrir dialog → QTreeWidget tem N itens → QTextBrowser tem HTML não-vazio.
- `clicarNoFilho_carregaHtmlNovo`: setCurrentItem(child) → QTextBrowser muda.
- `trocarModo_recarregaHtmlERefiltraArvore`: modo=Infantil → nós `adulto_only` (Lucene avançado, Sinergia) ocultos; trocar para Adulto → reaparecem; HTML do nó atual muda de string `infantil` para `adulto`.
- `buscarPorTitulo_ocultaNosNaoBatentes`: digitar "deck" no search → só nós com "deck" no título ficam visíveis.
- `persistencia_modo_roundTrip`: trocar para Infantil → fechar dialog → abrir novo dialog → modo=Infantil aplicado.
- `persistencia_noAtual_roundTrip`: selecionar nó X → fechar → reabrir → nó X selecionado e HTML carregado.
- `placeholderVgc_renderizaHtmlPadrao`: clicar em qualquer nó VGC → HTML contém "em desenvolvimento".
- `jsonAusente_dialogNaoCrasha`: simular falha de carregamento → dialog abre com mensagem de erro, sem crash.

### Smoke test manual

1. Abrir o app, pressionar F1 → DialogoAjuda abre com sidebar + área de conteúdo.
2. Modo default = Adulto, nó default = `boas_vindas`.
3. Clicar em `regras` → expande sub-nós; clicar em `regras.comecar` → HTML carrega.
4. Trocar para Infantil → nós Adulto-only somem; HTML troca para versão simples.
5. Digitar "carta" na busca → árvore filtra; apagar busca → árvore volta.
6. Clicar em qualquer nó VGC → mostra placeholder.
7. Fechar e reabrir → modo e nó preservados (QSettings).
8. Verificar persistência em `~/.config/ptcgviewer/PokemonTCGViewer.conf` → seção `[Ajuda]`.

## Riscos e mitigações

- **HTML grande dentro de JSON é desconfortável de editar**: mitigação — usar conteúdo direto com escape de aspas (`\"`) e quebras de linha (`\n` no JSON, `<br>` no HTML quando necessário). Editor com schema-aware autocomplete (VSCode + json schema) ajuda. ROI de 1 arquivo > custo de edit.
- **JSON corrompido em pull request quebra o help inteiro**: mitigação — `test_modelo_ajuda` valida o parsing em CI, falha rápido. `placeholderVgc_renderizaHtmlPadrao` garante que estrutura mínima carrega.
- **Nó VGC clicado sem conteúdo confunde usuário**: mitigação — placeholder default tem texto claro: "Esta área cobrirá Pokémon VGC em versões futuras. Acompanhe o changelog."
- **`adulto_only` filtragem incompleta** (ex.: pai não-`adulto_only` mas filho `adulto_only`): mitigação — semântica explícita: filtragem é por nó, descendentes herdam só se também marcados. Documentar no header `modelo_ajuda.h`.
- **F31 muda o schema** depois e quebra o JSON pt-br: mitigação — campo `versao: 1` no top-level; parser valida e degrada graciosamente em mismatch.

## Estimativa

| Fase | Linhas C++ | HTML/JSON | Tempo aprox. |
|:-----|:-----|:-----|:-----|
| `ModeloAjuda` (h+cpp+testes) | ~250 | — | 1.5h |
| `DialogoAjuda` v2 (h+cpp+testes) | ~350 | — | 2h |
| `conteudo.json` — estrutura + 5 nós placeholder | ~30 | ~80 linhas JSON | 0.5h |
| `conteudo.json` — Boas-vindas + Atalhos + Créditos | — | ~100 linhas | 0.5h |
| `conteudo.json` — Regras de Jogo (10 sub-nós) | — | ~250 linhas | 2h |
| `conteudo.json` — Pesquisar (3 sub-nós) | — | ~80 linhas | 0.5h |
| `conteudo.json` — Aba Carta (1) + Decks (8 nós) | — | ~250 linhas | 1.5h |
| `conteudo.json` — Configurações (1) | — | ~30 linhas | 0.3h |
| Migração F30.0 + cleanup `.qrc` | ~10 | — | 0.5h |
| **Total** | **~640** | **~790** | **~9h** |
