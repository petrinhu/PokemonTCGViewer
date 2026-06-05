# Capítulo 1 — Arquitetura & Design

**Auditoria 2026-06-05 · Especialista: software-architect (+ tech-lead)**

[← Índice mestre](2026-06-05-indice.md)

---

## Resumo

A arquitetura de 4 camadas (`apresentacao → servico → dominio ← infraestrutura`) permanece **saudável apesar de o projeto ter dobrado de tamanho** (51 → ~110 arquivos). Os pilares confirmados na auditoria anterior — C1/C2/C3/C4/N1/N2/N10 — seguram firmes: o domínio continua puro (sem dependências de UI/rede/SQL), nenhum *header* de apresentação importa infraestrutura, e as interfaces respeitam o limite de métodos.

Os módulos novos da feature F34 (`lucene_builder`, `filtros_client`) são **exemplares** e mantêm a disciplina N10. Os achados novos são **débito de manutenibilidade**, não falhas estruturais: a `JanelaPrincipal` cresceu para *god module* e algumas constantes/widgets fugiram das convenções `CONTRACT.md`.

## Método

Revisão estática das fronteiras de camada, contagem de linhas por arquivo/função (`tokei` + inspeção), verificação de *includes* cruzados entre camadas, e mapeamento das convenções de `CONTRACT.md §5.3 / §6.1 / §6.2`.

## Achados

| ID | Sev. | Arquivo:linha | Descrição | Recomendação | TODO |
| :--- | :--- | :--- | :--- | :--- | :--- |
| AUD-ARQ-1 | 🟠 IMPORTANTE | `janela_principal.cpp:1` (1158L) | *God module*: cresceu de 254→1158 linhas. `abrirSobre()` ~160L (HTML inline), `configurarMenuBar()` ~233L, `configurarToolBar()` ~77L violam §6.2 (funções > 40L). Regressão de A9/C3. | Extrair `DialogoSobre` + `ConstrutorMenuPrincipal`; quebrar funções > 40L. | Novo (relaciona F39) |
| AUD-ARQ-2 | 🟠 IMPORTANTE | `exportador_pdf_decklist.cpp:57`; `regulamentos.cpp:6,16` | 3 constantes em `kCamelCase` (`kOrdem`/`kSemFiltro`/`kVazio`) violam §6.1 (constantes globais devem ser `ALL_CAPS`). | Renomear para `ALL_CAPS` (`ORDEM`/`SEM_FILTRO`/`VAZIO`). | Novo |
| AUD-ARQ-3 | 🟢 COSMÉTICO | `janela_principal.h:105-116,141-142` | *Dead code* do F39: 8 membros com 0 usos + métodos vestigiais `criarWidgetAbas`/`fecharAba` + *actions* `m_act_modo_tcg`/`m_act_modo_vgc` nunca conectadas. | Remover membros/métodos/actions mortos. | Novo (relaciona F39/F35) |
| AUD-ARQ-4 | 🟢 COSMÉTICO | `infraestrutura/CMakeLists.txt` | Linka `Qt6::Gui` sem usar nenhum tipo Gui — dependência supérflua que arrisca acoplar infra à camada gráfica. | Remover `Qt6::Gui` do *target* de infraestrutura. | Novo |
| AUD-ARQ-5 | 🟢 COSMÉTICO | `painel_detalhe_carta.cpp:171` | Hex `#C0992A` (VSTAR POWER) hardcoded fora do tema. | Criar token `tema::vstar()`. | Novo (padrão F25.0.4/F25.0.5) |
| AUD-ARQ-6 | 🟢 COSMÉTICO | `aba_vgc.cpp:43`; `dialogo_busca_avancada.cpp:78` | `setStyleSheet` inline + *magic numbers* de layout (`resize(640,760)`, `setRange(0,360)`). Sem cores hardcoded. | Extrair `constexpr` nomeadas para os números de layout. | Novo |

## Veredito sobre itens anteriores e checklist de arquitetura

| Item | Estado | Observação |
| :--- | :---: | :--- |
| C1 (0 include de infra em *headers* de apresentação) | ✅ | Mantido. |
| C2 (interfaces ≤ 5 métodos) | ✅ | Mantido. |
| C3 (funções coesas / limite de tamanho) | ⚠ | **Regrediu** via `janela_principal`. Capturado em AUD-ARQ-1. |
| C4 (separação de responsabilidades) | ✅ | Majoritário. |
| A2 (camadas funcionais) | ✅ | Funcional. |
| A7 (hub de tema sem cross-ref) | ⚠ | Aceitável — `tema.h` é hub usado 16×. |
| A9 (tamanho de arquivo/módulo) | ⚠⚠ | **Regrediu**: `janela_principal` 1158L; `aba_deckbuilder` 636L; `dialogo_busca_avancada` 480L. |
| N1 | ✅ | Confirmado corrigido. |
| N2 | ✅ | Confirmado corrigido. |
| N10 | ✅ | Mantido nos módulos originais (mas **não propagado** ao código novo — ver Capítulo 3). |

**Conclusão.** A estrutura macro está íntegra e os módulos novos de F34 são modelo de boa prática. O risco do capítulo é manutenibilidade: a `JanelaPrincipal` virou *god module* e precisa de decomposição (AUD-ARQ-1) antes que o débito A9 contamine os próximos *features*. Nenhum achado deste capítulo é bloqueador de release por si só; todos são IMPORTANTE/COSMÉTICO.
