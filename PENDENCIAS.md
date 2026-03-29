# Pendências

## Funcionalidades

| # | Descrição | Prioridade | Status |
|---|-----------|-----------|--------|
| 1 | Arquitetura 4 camadas | CRÍTICA | ✅ |
| 2 | APIs TCGdex + Scrydex | CRÍTICA | ✅ |
| 3 | API Limitless TCG | ALTA | ✅ |
| 4 | Cache SQLite | ALTA | ✅ |
| 5 | Criptografia AES-256 | ALTA | ✅ |
| 6 | UI dark com abas | ALTA | ✅ |
| 7 | Correção de rede (URL, SSL, parsing) | CRÍTICA | ✅ |
| 7.1 | Loading spinner com % real | ALTA | ✅ |
| 7.2 | Avisos de erro/sucesso na UI | ALTA | ✅ |
| 8 | AbaCarta busca dados completos | CRÍTICA | ✅ |
| 9 | Número no formato NUMERO/TOTAL | ALTA | ✅ |
| 10 | Fallback de imagem webp → jpg → png + QPointer | ALTA | ✅ |
| 11 | QDebug em pontos críticos | ALTA | ✅ |
| 12 | Status bar visível na AbaCarta | ALTA | ✅ |
| 13 | Tela do Pokémon: habilidades, separador de Vstar Power e GX Attack (quando existirem) | ALTA | ✅ |
| 14 | Filtros na tela de pesquisa não funcionam | ALTA | ✅ |
| 15 | Sistema de tema Breeze Light/Dark: integrar Theme.h/Theme.cpp em `src/apresentacao/tema/`, substituir todos os estilos hardcoded, aplicar via `Theme::aplicar()` no `main.cpp` | ALTA | ✅ |
| 15.1 | Botão de alternância de tema (Light/Dark/Auto) na barra de título com `Theme::setMode()` | ALTA | ✅ |
| 15.2 | Aplicar estilo de botões, abas e inputs conforme QSS do Theme (flat com hover/pressed do Breeze) em todos os widgets | ALTA | ✅ |
| 16 | Ícones de tipo do Pokémon (Fire, Water etc.) usando imagens webp de `/resources/images`, alinhados na mesma linha do texto de tipo | ALTA | ✅ |
| 17 | Botão alternar tema: usar sun.png / moon.png / os_dois.png como ícone, tamanho fixo 36×36 | ALTA | ✅ |
| 18 | Filtros devem aplicar ao grid já carregado (reaplicar ao marcar/desmarcar chip) | ALTA | ✅ |
| 19 | Não buscar cartas da API TCGdex/Poke — remover ou desabilitar esta fonte de busca | ALTA | ❌ |
| 20 | Ícone de tipo do Pokémon ainda não aparece (QLabel RichText não renderiza `<img src='qrc://...'>`) | ALTA | ✅ |
| 21 | Botão de reload (⟳) na barra de pesquisa para recarregar o último resultado | MÉDIA | ✅ |
| 22 | Refatorar filtros: substituir dropdown por chips/pills toggleáveis inline abaixo da barra de busca | ALTA | ✅ |
| 23 | Na tela da carta, clicar na imagem abre splash com zoom (limitado ao tamanho da tela) | ALTA | ❌ |
| 24 | Na tela da carta, exibir quantidade de dano dos golpes | ALTA | ❌ |

## Testes e Qualidade

| # | Descrição | Prioridade | Status |
|---|-----------|-----------|--------|
| T1 | Testes unitários com QtTest por módulo | MÉDIA | ❌ |
| T2 | Análise estática: cppcheck `--enable=security` + clang-tidy com checks de segurança | MÉDIA | ❌ |
| T3 | Fuzzing de inputs de busca de cartas (afl++ ou libFuzzer) | MÉDIA | ❌ |
| T4 | Análise dinâmica de memória: AddressSanitizer (ASan) + UndefinedBehaviorSanitizer (UBSan) | ALTA | ❌ |
| T5 | Scanning de dependências: trivy ou dependency-check | MÉDIA | ❌ |
| T12 | Busca de CVEs nas dependências (Qt6, OpenSSL, SQLite): `trivy fs .` + `grype` + consulta ao NVD/OSV | ALTA | ❌ |
| T6 | Teste de API com hurl ou ffuf (TCGdex, Scrydex, Limitless) | MÉDIA | ❌ |
| T7 | Scanning de binário Qt: ghidra headless ou radare2 | BAIXA | ❌ |
| T8 | Verificação de secrets no repositório: gitleaks ou trufflehog | ALTA | ❌ |
| T9 | Teste de rede automatizado: nmap | BAIXA | ❌ |
| T10 | Teste de SQL injection no SQLite: sqlmap (se aplicável) | MÉDIA | ❌ |
| T11 | Fuzzing de protocolos de rede com afl++ ou libFuzzer | MÉDIA | ❌ |

## Auditoria Técnica (Staff/Principal Engineer)

| # | Pré-requisito | Descrição | Prioridade | Dificuldade | Status |
|---|--------------|-----------|-----------|-------------|--------|
| A1 | — | **Descoberta e Modelagem**: mapear linguagens, estrutura de diretórios, módulos, dependências, build files e presença de testes automatizados | ALTA | BAIXA | ❌ |
| A2 | A1 | **Auditoria de Arquitetura e Camadas**: validar aderência estrita às 4 camadas (apresentacao, servico, dominio, infraestrutura); detectar violações de separação (ex: lógica de negócio na UI, chamadas diretas à API em widgets) | CRÍTICA | MÉDIA | ❌ |
| A3 | A1 | **Auditoria de UI/UX e Acessibilidade**: executar ferramentas CLI de análise de acessibilidade e UX disponíveis; diagnosticar causa de falhas e propor correções | MÉDIA | MÉDIA | ❌ |
| A4 | A1 | **QA Geral (C++)**: análise estática com cppcheck + clang-tidy; build estrito com `-Wall -Wextra -Wpedantic -Werror`; execução de testes existentes | ALTA | MÉDIA | ❌ |
| A5 | A4 | **Análise Estática e Dinâmica C/C++**: `cppcheck --enable=all --inconclusive`; clang-tidy em todos os `.cpp`; detectar memory leaks, UB, misuse de ponteiros, violações de RAII | ALTA | ALTA | ❌ |
| A6 | T1 | **Cobertura de Testes C/C++**: compilar com `--coverage`; executar testes; gerar relatório com gcov + lcov + genhtml; extrair % de cobertura por módulo | ALTA | ALTA | ❌ |
| A7 | A2 | **Análise de Dependências e Acoplamento**: gerar grafo de includes; construir DAG; detectar ciclos de dependência (erro crítico), includes redundantes e headers com acoplamento excessivo | ALTA | ALTA | ❌ |
| A8 | A1 | **Consistência .h vs .cpp**: validar funções declaradas mas não implementadas, implementadas mas não declaradas, assinaturas divergentes, inline incorreto, const-correctness e qualificadores (noexcept) | MÉDIA | MÉDIA | ❌ |
| A9 | A2 · A7 | **Análise Arquitetural Geral**: classificar coesão (alta/baixa), acoplamento (baixo/médio/alto), detectar "god objects" e violações de SRP/OCP/LSP/ISP/DIP | ALTA | ALTA | ❌ |
| A10 | A3–A9 | **Relatório Final de Auditoria**: score global (UX, QA, C/C++, Arquitetura); cobertura total; sumário de problemas por severidade (CRÍTICO/MÉDIO/BAIXO); top issues; análise de dependências; correções propostas com patches unificados | CRÍTICA | ALTA | ❌ |

## Conformidade com CONTRACT.md

| # | Seção CONTRACT | Descrição | Prioridade | Status |
|---|---------------|-----------|-----------|--------|
| C1 | §5.1 Arquitetura + §3-D DIP | **Violação crítica de arquitetura**: `apresentacao/` inclui diretamente `infraestrutura/` (`ClienteHttp`, `GerenciadorCacheCartas`, `GerenciadorBancoDados`, `GerenciadorChaves`) em `janela_principal`, `aba_pesquisa`, `aba_carta`, `grid_cartas`, `painel_detalhe_carta`. Deve depender apenas de `servico/` e `dominio/` via interfaces | CRÍTICA | ❌ |
| C2 | §2.1 Abstração + §3-D DIP | **Faltam interfaces de infraestrutura**: criar `IClienteHttp` e `IGerenciadorCache` para desacoplar a camada de apresentação das implementações concretas de rede e cache | ALTA | ❌ |
| C3 | §6.2 Funções | **Funções acima de 40 linhas (MUST)**: `tema.cpp:gerarQss()` (270L), `painel_detalhe_carta.cpp:exibirCarta()` (158L), `aba_pesquisa.cpp:configurarLayout()` (75L), `aba_pesquisa.cpp:aplicarFiltros()` (60L), `janela_principal.cpp:configurarUI()` (54L) — todas devem ser decompostas | MÉDIA | ❌ |
| C4 | §6.5 Constantes | **Magic numbers sem nome**: `260×360` (tamanho carta) repetido 3x em `painel_detalhe_carta.cpp`; `36` (botão tema); `16/14` (ícones de tipo) — substituir por `constexpr` nomeadas | BAIXA | ❌ |
| C5 | §7.3 Acessibilidade | **Tooltips ausentes em elementos interativos (MUST)**: chips de filtro (ex, mega, gx, v, single) e campo/botão de busca não têm `setToolTip()` — apenas `m_btn_reload` e `m_btn_tema` têm | ALTA | ❌ |
| C6 | §7.3 Acessibilidade | **Imagens de carta sem `setAccessibleName()` (MUST)**: imagens no `GridCartas` não têm nome acessível descritivo (WCAG AA) | MÉDIA | ❌ |
| C7 | §7.3 Acessibilidade | **Tab order não definido (MUST)**: nenhuma chamada a `setTabOrder()` em `apresentacao/` — navegação por teclado na tela de pesquisa é indefinida | MÉDIA | ❌ |
| C8 | §7.1 Responsividade | **Requisições sem cancelamento (MUST)**: operações de rede > 3s não são canceláveis — falta mecanismo de abort/timeout configurável no `ClienteHttp` exposto via serviço | MÉDIA | ❌ |
