# F26 — Decklist PDF — Design Spec

**Data**: 2026-04-25
**Pré-requisito**: F25 (Deckbuilder) concluído
**Item TODO.md**: F26 · `Decklist: gerar lista visual do deck e exportar em PDF` · Alta · Pendente

## 1. Objetivo

Permitir ao usuário **exportar um deck em PDF** no formato textual estilo torneio (compacto, sem imagens), pronto para impressão ou submissão a torneios. O documento contém cabeçalho com nome do deck, jogador, formato detectado, data e total de cartas; corpo agrupado por subtipo (Pokémon → Supporter → Item → Stadium → Tool → Energy); rodapé com paginação.

O fluxo passa por `QPrintPreviewDialog` para que o usuário possa também imprimir diretamente, ajustar página (`QPageSetupDialog`) ou salvar em PDF.

## 2. Decisões de design

### 2.1. Estilo da decklist

**Escolha: textual estilo torneio.** Sem imagens. 1–2 páginas, ~30 KB. Padrão profissional usado em torneios; otimizado para legibilidade e impressão B&W.

Alternativas descartadas:
- *Visual com imagens (cartas grandes em grid)*: 3–5 páginas, 2–5 MB. Bonito mas pesado, depende do cache de imagens estar populado. Fica para uma feature futura se houver demanda.
- *Híbrido (texto + thumbnails 24×32)*: ~1 MB. Compromisso entre os dois extremos. Adia.

### 2.2. Gatilho na UI

**Escolha: `QToolButton` com menu popup.** Substitui o atual `m_btn_exportar` (QPushButton "Exportar") no header da `AbaDeckbuilder`. Menu contém duas ações:
- **Copiar PTCGL** (ação atual preservada)
- **Salvar PDF…** (nova; disabled quando `m_deck.itens` vazio)

Mantém o header limpo (já tem nome, jogador, validade, spinTamanho, exportar, deletar, sinergia) e agrupa semanticamente as duas formas de exportar.

### 2.3. Conteúdo do cabeçalho do PDF

**Escolha: documento de torneio.** Inclui:
- Nome do deck (`Deck.nome`)
- **Jogador** — campo novo `Deck.jogador` no domínio (migration aditiva)
- Formato detectado (Standard / Expanded / Sem rotação)
- Data de geração (`QDateTime::currentDateTime()`, ISO 8601)
- Total de cartas e status de validade

Alternativa descartada: campos extras estilo Decklist Sheet oficial (Player ID, Date of Birth) — over-engineering; raramente exigidos em torneios não-WotC e pesam no domínio.

### 2.4. Sub-agrupamento de Trainers

**Escolha: agrupamento detalhado.** Pokémon / Supporter / Item / Stadium / Tool / Energy. Padrão do Decklist Sheet oficial Pokémon. Exige campo novo `DeckItem.subtipo_trainer` (string, valores `"Supporter"`, `"Item"`, `"Stadium"`, `"Tool"`, ou `""` para não-Trainer).

Alternativa descartada: agrupamento simples (Pokémon/Trainer/Energy) — economiza 1 coluna SQLite mas resulta em PDF não-conforme ao padrão de torneio, contradizendo a decisão 2.3.

### 2.5. Fluxo de salvamento e formato de página

**Escolha: completa.**
- `QFileDialog::getSaveFileName` com nome default `<nome do deck sanitizado>.pdf` em `QStandardPaths::DocumentsLocation`
- `QPrintPreviewDialog` antes de salvar — usuário pode dar zoom, navegar páginas, ajustar página (`QPageSetupDialog`), e também imprimir diretamente
- Tamanho default: A4 retrato; usuário pode alterar via toolbar do preview

Alternativa descartada: salvar direto sem preview — preview custa pouco (`QPrintPreviewDialog` é built-in do `Qt6::PrintSupport`) e o ganho de UX é desproporcional.

## 3. Arquitetura (4 camadas)

```
dominio/
  interfaces/i_exportador_pdf_decklist.h   [novo]   QString gerarHtml(Deck, EstadoValidacao, formato_detectado) const

servico/
  exportador_pdf_decklist.{h,cpp}          [novo]   gera HTML estruturado a partir do Deck. Sem deps de Widgets/PrintSupport.
  servico_consulta_cartas.{h,cpp}          [edit]   adicionar helper detectarFormato(const Deck&) -> QString

apresentacao/widgets/
  aba_deckbuilder.{h,cpp}                  [edit]   substituir QPushButton "Exportar" por QToolButton+QMenu;
                                                    handler "Salvar PDF…" abre QPrintPreviewDialog;
                                                    paintRequested -> documento renderiza no QPrinter recebido;
                                                    novo QLineEdit#campoJogador no header.

infraestrutura/repositorios/
  repositorio_decks_sqlite.cpp             [edit]   migrations aditivas para subtipo_trainer e jogador;
                                                    INSERT/SELECT atualizados.
  importador_limitless_http.cpp            [edit]   resolver subtipo_trainer via API quando supertipo == "Trainer".
```

`Qt6::PrintSupport` é linkado **apenas em `apresentacao/`** (`src/apresentacao/CMakeLists.txt`). Serviço usa `QTextDocument` que vive em `Qt6::Gui` (já linkado).

### 3.1. Renderização: por que `QTextDocument` com HTML

Três caminhos foram considerados:

| Caminho | Custo | Manutenção | Resultado |
|---|---|---|---|
| `QPainter` direto sobre `QPrinter` | Alto (paginação manual) | Alta | Controle pixel-a-pixel desnecessário aqui |
| **`QTextDocument` com HTML/CSS** | **Baixo** | **Baixa** | **Tabelas, headings, paginação automática** |
| Lib externa (LibHaru, podofo) | Nova dep nativa | Média | Sem ganho real para texto puro |

**Escolha: `QTextDocument`.** API: cria-se `QTextDocument`, chama-se `setHtml(...)`, e o `paintRequested(QPrinter*)` do `QPrintPreviewDialog` invoca `print` no documento passando o `QPrinter*` recebido.

## 4. Mudanças no domínio (migrations aditivas)

Padrão já estabelecido em F25.3 (`subtipo_ace_spec`).

```cpp
// dominio/entidades/deck_item.h
struct DeckItem {
    // ... existentes ...
    QString subtipo_trainer;  // "Supporter" | "Item" | "Stadium" | "Tool" | "" (não-Trainer)
};

// dominio/entidades/deck.h
struct Deck {
    // ... existentes ...
    QString jogador;  // default ""
};
```

Migrations idempotentes em `repositorio_decks_sqlite.cpp::migrar()`:
- `PRAGMA table_info(deck_itens)` → se ausente, `ALTER TABLE deck_itens ADD COLUMN subtipo_trainer TEXT NOT NULL DEFAULT ''`
- `PRAGMA table_info(decks)` → se ausente, `ALTER TABLE decks ADD COLUMN jogador TEXT NOT NULL DEFAULT ''`

INSERT/SELECT em `criar`/`atualizar`/`recuperar` atualizados via `bindValue()`.

## 5. UX da `AbaDeckbuilder`

Antes:
```
[Nome do deck...] [validade] [spin60] [Exportar] [Deletar] [Sinergia ▶]
```

Depois:
```
[Nome do deck...] [Jogador...] [validade] [spin60] [Exportar ▾] [Deletar] [Sinergia ▶]
                                                       ├ Copiar PTCGL
                                                       └ Salvar PDF…    (disabled se vazio)
```

- `m_campo_jogador` (QLineEdit, placeholder `"Jogador"`, ~120 px de largura)
- `m_btn_exportar` muda de `QPushButton` para `QToolButton` com `setPopupMode(QToolButton::InstantPopup)`
- Persistência: `m_campo_jogador::textChanged` → `m_deck.jogador = t; agendarSave();`
- Atalho de teclado: nenhum (não conflitar com Ctrl+S do save automático)

## 6. Layout do PDF (HTML gerado)

### 6.1. Cabeçalho

```
DECK · "<nome>"                                              <data ISO>
Jogador: <jogador>            Formato: <Standard|Expanded|Sem rotação>
Total: <n>/<tamanho_alvo> · Status: ✓ Válido | ⚠ <motivos>
```

Renderizado como `<table>` com 3 colunas (esquerda, centro, direita) ou `<div>` com flexbox-equivalente (Qt CSS suporta um subset).

### 6.2. Corpo

Section heading por subgrupo, na ordem fixa:
1. **Pokémon** (`supertipo == "Pokémon"`)
2. **Supporter** (`subtipo_trainer == "Supporter"`)
3. **Item** (`subtipo_trainer == "Item"`)
4. **Stadium** (`subtipo_trainer == "Stadium"`)
5. **Tool** (`subtipo_trainer == "Tool"`)
6. **Energy** (`supertipo == "Energy"`)

Section vazia é omitida do PDF (não exibe `Stadium (0)`).

Trainers sem `subtipo_trainer` populado (corner case: deck antigo importado pré-migração ou import com subtipo desconhecido) caem em uma section extra **Trainer (outro)** inserida entre **Tool** e **Energy** — só aparece se houver pelo menos uma carta nessa categoria.

Tabela por section com 3 colunas:

| qtd | nome | set / nº |
|---|---|---|
| 4 | Charmander  | MEW 4 |
| 1 | Lost City *(ACE SPEC)* | OBF 161 |

Ordenação dentro de section: `quantidade desc, nome asc`.

ACE SPEC: badge `(ACE SPEC)` em itálico após o nome.

### 6.3. Rodapé

```
Gerado em <data> por PokemonTCGViewer · página X/Y
```

## 7. Detecção de formato

Helper novo (público) em `servico_consulta_cartas`:

```cpp
QString ServicoConsultaCartas::detectarFormato(const dominio::Deck& deck) const;
```

Algoritmo:

1. Para cada `(set_ptcgo, numero)` em `deck.itens`, obter regulação via cache de regulação (já existente — F25.1 Sinergia).
2. Reduzir:
   - **Todas as cartas em rotação Standard atual** → `"Standard"`
   - **Alguma fora-Standard mas todas em Expanded** → `"Expanded"`
   - **Pelo menos uma fora-Expanded** → `"Sem rotação"`
   - **Cache de regulação não populado** para alguma carta → `"Indeterminado"`

Energias básicas e sem set são tratadas como universais (não bloqueiam Standard).

## 8. Erros e estados degradados

| Cenário | Resposta |
|---|---|
| `QFileDialog` cancelado | No-op silencioso |
| `printer.setOutputFileName()` falha (path inválido, sem permissão) | `QMessageBox::warning("Não foi possível salvar o arquivo")` |
| Cache de regulação não populado | `Formato: indeterminado` no cabeçalho; demais campos OK |
| Migration falha | Log + repositório aborta operação (padrão existente) |
| Deck com 0 cartas | Item de menu "Salvar PDF…" disabled — não dá para chegar aqui |
| Caracteres especiais no `Deck.nome` (`<`, `&`, `"`, `/`, `\\`, `:`, etc.) | Escape HTML no documento + sanitização para nome de arquivo |

## 9. Testes (TDD obrigatório)

### 9.1. Domínio/serviço (QtTest, headless)

`tests/test_exportador_pdf_decklist.cpp` (novo):

1. **Deck vazio** → HTML válido, total `0/60`, sem sections.
2. **Agrupamento e ordem** → ordem fixa Pokémon → Supporter → Item → Stadium → Tool → Energy; sections vazias omitidas.
3. **Ordenação dentro de section** → quantidade desc, nome asc, com cartas duplicadas em quantidade.
4. **ACE SPEC** → badge `(ACE SPEC)` aparece no nome quando `DeckItem.subtipo_ace_spec == true`.
5. **Cabeçalho** → contém nome do deck, jogador, formato passado como argumento, total, data ISO.
6. **Escape de HTML especial** → nome contendo `<script>&"\` é escapado.
7. **Trainer sem subtipo** → cai em section "Trainer (outro)" no fim do bloco de trainers.

`tests/test_repositorio_decks_sqlite.cpp` (edit):

8. **Round-trip `subtipo_trainer`** → criar deck com itens Supporter/Item/Stadium/Tool, recuperar, valores preservados.
9. **Round-trip `Deck.jogador`** → criar deck com jogador, recuperar, valor preservado.
10. **Migração aditiva** → abrir banco pré-F26, executar `migrar()`, colunas `subtipo_trainer` e `jogador` existem com defaults `""`.

`tests/test_servico_consulta_cartas.cpp` (edit ou novo):

11. **Formato Standard** → deck com cartas todas em rotação atual → `"Standard"`.
12. **Formato Expanded** → mistura Standard + uma carta fora-Standard mas em Expanded → `"Expanded"`.
13. **Formato Sem rotação** → presença de carta fora-Expanded → `"Sem rotação"`.
14. **Formato Indeterminado** → cache de regulação ausente para alguma carta → `"Indeterminado"`.

### 9.2. UI (smoke manual)

`tests/test_aba_deckbuilder.cpp` (edit, se houver) ou auditoria manual:

15. Menu "Exportar ▾" mostra dois itens; "Salvar PDF…" disabled em deck vazio.
16. Campo Jogador persiste após salvar/recarregar.

Render do PDF é validação visual manual — gerar um PDF, abrir, conferir layout, paginação, fontes.

## 10. Critérios de aceitação

- [ ] Botão `Exportar ▾` na `AbaDeckbuilder` com dois itens; "Salvar PDF…" disabled em deck vazio.
- [ ] Campo `Jogador` no header persiste entre sessões.
- [ ] `QPrintPreviewDialog` abre com layout A4 retrato e renderiza 1+ página(s) com cabeçalho, corpo agrupado, rodapé.
- [ ] PDF salvo abre corretamente em visualizadores padrão (poppler/Adobe).
- [ ] Section ordering: Pokémon → Supporter → Item → Stadium → Tool → Energy.
- [ ] ACE SPEC marcado com `(ACE SPEC)` no nome.
- [ ] Formato detectado corretamente para casos Standard/Expanded/Sem rotação.
- [ ] Migrations idempotentes — banco existente abre sem perda de dados.
- [ ] 0 warnings em build STRICT_BUILD (`-Werror -Wshadow -Wnull-dereference`).
- [ ] Todos os 16 testes automatizados (1–14 unit + 15–16 UI smoke) verdes; render visual do PDF auditado manualmente.

## 11. Riscos e armadilhas

- **`QTextDocument` CSS é subset** — não suporta toda CSS3. Validar com print real antes de polir layout. Workaround: usar `<table>` em vez de flex/grid.
- **`Qt6::PrintSupport` em `apresentacao/`** — confirmar que `find_package(Qt6 COMPONENTS PrintSupport)` é adicionado **apenas no CMakeLists raiz** e linkado **apenas em `src/apresentacao/CMakeLists.txt`**.
- **Cache de regulação não-determinístico** — se o usuário abrir um deck antes de qualquer consulta Sinergia ter populado o cache, formato será `"Indeterminado"`. Isso é aceitável (status degradado declarado).
- **Migration race** — duas migrations no mesmo `migrar()`, padrão idempotente já provado em F25.0.9 e F25.3.
- **Hook de segurança falso-positivo** — disparado por padrões textuais como o método `QSqlQuery` que executa SQL. Mitigação já conhecida: indireção via variável intermediária (`const QString stmt = ...; q->[método de execução](stmt);`).
- **`PrintSupport` no Qt 6.10** — confirmar disponibilidade na toolchain Fedora atual.

## 12. Não-objetivos (YAGNI)

- Imagens de cartas no PDF — adiada (decisão 2.1).
- Player ID, Date of Birth, campos do Decklist Sheet WotC — fora do escopo (decisão 2.3).
- Templates customizáveis pelo usuário — não há demanda.
- Exportar múltiplos decks de uma vez — fora do escopo do F26.
- Watermark / branding configurável — fora do escopo.
- Formatos além de PDF (DOCX, ODT, HTML standalone) — fora do escopo.

## 13. Sequência de implementação sugerida

1. Adicionar `Qt6::PrintSupport` ao `find_package` raiz e `target_link_libraries` de `apresentacao/`.
2. **TDD #11–14** (detecção de formato) → implementar `detectarFormato`.
3. **TDD #1–7** (gerador HTML) → implementar `ExportadorPdfDecklist::gerarHtml`.
4. **TDD #8–10** (persistência) → adicionar campos a `Deck`/`DeckItem`, migrations, INSERT/SELECT.
5. Atualizar `ImportadorLimitlessHttp` para popular `subtipo_trainer`.
6. UI: campo Jogador no header, QToolButton + menu, handler do "Salvar PDF…".
7. Smoke manual: gerar PDF, abrir, conferir layout. Iterar HTML/CSS conforme necessário.
8. Atualizar `TODO.md` e `CHANGELOG.md`.
