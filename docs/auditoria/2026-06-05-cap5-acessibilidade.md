# Capítulo 5 — Acessibilidade (WCAG 2.2 AA + LBI)

**Auditoria 2026-06-05 · Especialista: accessibility-specialist**

[← Índice mestre](2026-06-05-indice.md)

---

## Resumo

A fundação de acessibilidade é **parcial**: C5/C6/C7 estão presentes e a *menubar* do F39 é **exemplar**. Porém o app está **abaixo de WCAG 2.2 nível AA** (cumpre o nível A apenas parcialmente). Há **2 barreiras críticas transversais** (teclado e foco visível) somadas a um **problema sistêmico de contraste**. A **LBI (Lei Brasileira de Inclusão) art.63 é bloqueador legal** — acessibilidade aqui não é opcional.

## Método

Auditoria por critério WCAG 2.2 (nível A e AA), cálculo de razão de contraste sobre os tokens das paletas Claro e Escuro (`tema.cpp`), inspeção de `focusPolicy`/`keyPressEvent`/`accessibleName`/`setTabOrder` nos widgets novos, e revisão das regras de foco em `breeze.qss.in`.

## Achados

| ID | Sev. | WCAG | Arquivo:linha | Descrição | Recomendação | TODO |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| AUD-A11Y-1 | 🔴 CRÍTICO | 2.1.1 / 4.1.2 | `grid_cartas.cpp:14-37` (`LabelCartaClicavel`) | *Card* da grade é `QLabel` sem `focusPolicy`/`keyPressEvent`, só `mousePress`. **Inalcançável e inacionável por teclado.** | Trocar por `QPushButton` OU adicionar `focusPolicy` + `keyPressEvent`. | Novo |
| AUD-A11Y-2 | 🔴 CRÍTICO | 2.4.7 / 2.4.11 / 2.4.13 | `breeze.qss.in:2,91-92` | `outline:0` global remove o foco nativo; `:focus` só existe em campos de texto. Botões/chips/radios/checkboxes/cards **sem indicador de foco**. | Regra `:focus` com contorno ≥ 2 px. | Novo |
| AUD-A11Y-3 | 🔴 CRÍTICO | 1.4.3 / 1.4.11 | `tema.cpp:34-68` (paleta Claro) | Reprova em massa: SubTexto 3.05:1, Acento/FocusHalo 2.18:1, Positivo 2.52:1, Negativo 3.73:1, Aviso 1.92:1, Borda 1.56:1. Premissa de `CONTRACT §7.3` está errada (real 4.26:1). | Escurecer os tokens até ≥ 4.5:1 (texto) / ≥ 3:1 (não-texto). | Relaciona CONTRACT §7.3 |
| AUD-A11Y-4 | 🟠 IMPORTANTE | 1.4.3 | `tema.cpp:51-68` (paleta Escuro) | SubTexto 3.51:1, Positivo 4.25:1, Negativo 2.87:1 (pior). | Clarear os tokens. | Relaciona AUD-A11Y-3 |
| AUD-A11Y-5 | 🟠 IMPORTANTE | 4.1.2 / 1.1.1 | `painel_lista_deck.cpp:83-114` (F38 `cbPivot`/`cbSelecionar`) | Sem `accessibleName`; o leitor anuncia "caixa de seleção" sem dizer de qual carta. | `setAccessibleName` por carta. | Relaciona F38 |
| AUD-A11Y-6 | 🟠 IMPORTANTE | 4.1.2 / 1.1.1 | `dialogo_busca_avancada.cpp:23-44,164-176` (F34.2 chips) | Chips de subtipo/letra sem `tooltip` nem `accessibleName`. | Adicionar ambos. | Relaciona F34.2 |
| AUD-A11Y-7 | 🟠 IMPORTANTE | 2.3.3 / 2.2.2 | `animacao_hover.cpp:12-48`; `fade_widget.cpp` | Sem `prefers-reduced-motion` nem *toggle* de movimento. | *Guard* `animacoesAtivas()` + *toggle* no F40. | Relaciona F40 |
| AUD-A11Y-8 | 🟠 IMPORTANTE | 2.5.8 (WCAG 2.2) | `dialogo_busca_avancada.cpp:42` | Chips de subtipo só têm `minimumHeight(28)`; largura pode ficar < 24 px (alvo de toque). | `setMinimumSize(≥24, ≥28)`. | Relaciona F34.2 |
| AUD-A11Y-9 | 🟠 IMPORTANTE | 3.3.2 / 1.3.1 | `tela_inicial.cpp:33-34`; `painel_busca_cartas.cpp:28-29` | *Placeholder* usado como rótulo, sem `accessibleName`. | `setAccessibleName`. | Novo |
| AUD-A11Y-10 | 🟠 IMPORTANTE | 2.4.3 / 1.3.1 | `dialogo_busca_avancada.cpp`; `dialogo_configuracoes.cpp` | Zero `setTabOrder` (C7 só cobriu `aba_pesquisa`). | Encadear `setTabOrder`. | Relaciona F40 |
| AUD-A11Y-11 | 🟢 COSMÉTICO | 1.4.1 | labels de status | Status verde distinguido só por cor (o texto também distingue, ok; a cor em si reprova contraste). | Resolve junto de AUD-A11Y-3. | — |
| AUD-A11Y-12 | 🟢 COSMÉTICO | 1.1.1 | toolbar | Emoji da toolbar ok (a *action* tem `text()`). | Não regredir. | — |
| AUD-A11Y-13 | 🟢 COSMÉTICO | 2.4.13 | FocusHalo Claro | 2.18:1. | Resolve junto de AUD-A11Y-3. | — |

## Veredito sobre itens anteriores

| Item | Estado | Observação |
| :--- | :---: | :--- |
| C5 (`setToolTip`) | ✅ | Mantido em 11 arquivos, mas há *gap* nos chips F34.2. |
| C6 (`accessibleName`) | ✅ | Mas é a única ocorrência (`grid_cartas.cpp:194`); as UIs novas não têm. |
| C7 (`setTabOrder`) | ⚠ | Parcial — só `aba_pesquisa.cpp:177-192`. |
| A3 (pares ≥ 4.5:1) | ❌ | **FALHA**: 16/25 pares reprovam. |

## Conclusão

A acessibilidade é a frente onde o app mais regrediu em relação à própria ambição declarada em `CONTRACT §7.3`. As **3 barreiras críticas** são transversais (afetam toda a UI, não um widget isolado) e a **LBI art.63 as torna bloqueadores de release**, não nits. O conserto é estrutural mas direto: (1) restaurar foco visível global, (2) tornar o *card* da grade um controle focável, (3) recalibrar as duas paletas de cor. **É mandatório um teste manual com Orca (leitor de tela) no Fedora KDE** antes de declarar conformidade — a análise estática prova as falhas, mas só o teste com leitor de tela confirma a correção.
