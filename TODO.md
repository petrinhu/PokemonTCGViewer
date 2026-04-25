# PokemonTCGViewer — Planejamento

Arquivo canônico de pendências, auditoria técnica e conformidade com o contrato.

## Legenda

- **Grupo**: `FUNC` (funcionalidade) · `TESTE` (teste/qualidade) · `AUDIT` (auditoria técnica) · `CONTRATO` (conformidade com regras mandatórias) · `BUG` (achado concreto de auditoria de código)
- **Prioridade**: `Crítica` · `Alta` · `Média` · `Baixa`
- **Pré-requisito**: `—` (nenhum) ou ID(s) de itens que precisam ser concluídos antes
- **Dificuldade**: `Alta` · `Média` · `Baixa`
- **Status**: ✅ Concluído · 🔄 Em andamento · 🟡 Parcial · ⏳ Pendente · 💡 Decisão tomada · 🎨 Pendente design · 🔍 Pendente verificação
- **Estado Auditado**: `—` (não auditado) · `✓` (auditado e aprovado) · `⚠` (auditado com ressalvas)

Última auditoria executada: **2026-04-24** — relatório completo em `reports/auditoria_final.md`.

## Tabela consolidada

| ID | Grupo | Descrição Técnica | Prioridade | Pré-requisito | Dificuldade | Status | Estado Auditado |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| F1 | FUNC | Arquitetura em 4 camadas (`dominio` / `servico` / `infraestrutura` / `apresentacao`) com dependências dirigidas de cima para baixo | Crítica | — | Alta | ✅ Concluído | ⚠ (violação DIP — ver C1, N1, N2) |
| F2 | FUNC | Integração inicial com APIs TCGdex e Scrydex (posteriormente substituídas por pokemontcg.io em 4632bfb) | Crítica | F1 | Alta | ✅ Concluído | ✓ |
| F3 | FUNC | Integração com API Limitless TCG (resultados de torneios via endpoints públicos) | Alta | F1 | Média | ✅ Concluído | ⚠ (N9 — sem limite de concorrência) |
| F4 | FUNC | Cache local em SQLite com TTL e limpeza de entradas obsoletas | Alta | F1 | Média | ✅ Concluído | ⚠ (N6 — `habilidades` omitida no cache) |
| F5 | FUNC | Criptografia AES-256 para chaves de API no armazenamento local | Alta | F1 | Alta | ✅ Concluído | ⚠ (N4 — retornos `EVP_*` ignorados) |
| F6 | FUNC | UI dark com sistema de abas (QTabWidget) para janela principal | Alta | F1 | Média | ✅ Concluído | ⚠ (N7 — `setStyleSheet` hardcoded) |
| F7 | FUNC | Correção de pilha de rede: URL, validação SSL e parsing de respostas | Crítica | F2 | Alta | ✅ Concluído | ⚠ (C8 — sem timeout/abort) |
| F7.1 | FUNC | Loading spinner com porcentagem real baseada em `QNetworkReply::downloadProgress` | Alta | F7 | Média | ✅ Concluído | ✓ |
| F7.2 | FUNC | Avisos visuais de erro e sucesso na UI (toast/status bar) | Alta | F7 | Baixa | ✅ Concluído | ✓ |
| F8 | FUNC | `AbaCarta` busca e exibe dados completos da carta (HP, tipos, ataques, habilidades) | Crítica | F2 | Alta | ✅ Concluído | ⚠ (N10 — lambda com `this` sem `QPointer`) |
| F9 | FUNC | Número da carta no formato `NUMERO/TOTAL` no título da aba | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F10 | FUNC | Fallback de imagem `webp → jpg → png` com `QPointer` para segurança pós-delete | Alta | F8 | Média | ✅ Concluído | ⚠ (N11 — `loadFromData` sem checar retorno) |
| F11 | FUNC | Logs `qDebug/qWarning` em pontos críticos (rede, parsing, cache) | Alta | F1 | Baixa | ✅ Concluído | ✓ |
| F12 | FUNC | Status bar sempre visível na `AbaCarta` | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F13 | FUNC | Tela de Pokémon: habilidades, separador de VSTAR Power e GX Attack quando existirem | Alta | F8 | Alta | ✅ Concluído | ⚠ (N10 no `painel_detalhe_carta`) |
| F14 | FUNC | Filtros funcionais na tela de pesquisa (por subtipo EX/Mega/GX/V/Single) | Alta | F6 | Média | ✅ Concluído | ⚠ (N12 — botão não desabilita) |
| F15 | FUNC | Sistema de tema Breeze Light/Dark: `Theme::aplicar()` centralizado | Alta | F6 | Alta | ✅ Concluído | ⚠ (C3 — `gerarQss` 270L; N7 parcial) |
| F15.1 | FUNC | Botão Light/Dark/Auto na barra de título invocando `Theme::setMode()` | Alta | F15 | Média | ✅ Concluído | ✓ |
| F15.2 | FUNC | Estilos QSS consistentes em botões, abas e inputs em todos os widgets | Alta | F15 | Alta | ✅ Concluído | ⚠ (N7 — `setStyleSheet` local restante) |
| F16 | FUNC | Ícones de tipo usando `.webp` de `resources/images/` alinhados inline | Alta | F13 | Média | ✅ Concluído | ✓ |
| F17 | FUNC | Ícones `sun.png` / `moon.png` / `os_dois.png` no botão de alternância, 36×36 | Alta | F15.1 | Baixa | ✅ Concluído | ⚠ (C4 — magic number 36) |
| F18 | FUNC | Filtros reaplicados dinamicamente ao grid carregado | Alta | F14 | Média | ✅ Concluído | ✓ |
| F19 | FUNC | Remoção/desabilitação das fontes TCGdex e Pokémon TCG API v1 | Alta | F2 | Baixa | ✅ Concluído | ✓ |
| F20 | FUNC | Render correto de ícone de tipo em `QLabel` (via construção manual) | Alta | F16 | Média | ✅ Concluído | ✓ |
| F21 | FUNC | Botão de reload (⟳) na barra de pesquisa | Média | F14 | Baixa | ✅ Concluído | ✓ |
| F22 | FUNC | Filtros como chips/pills toggleáveis abaixo da barra de busca | Alta | F14 | Média | ✅ Concluído | ⚠ (C5 — sem tooltip nos chips) |
| F23 | FUNC | Splash com zoom na carta ao clicar na imagem | Alta | F13 | Média | ✅ Concluído | ✓ |
| F24 | FUNC | Exibir quantidade de dano de cada golpe | Alta | F13 | Média | ✅ Concluído | ✓ |
| F28 | FUNC | Exibir resistências na ficha da carta entre fraqueza e recuo: adicionar `QVector<Resistencia>` em `CartaPokemon`, struct `Resistencia { tipo; valor }` em `dominio/entidades/`, parsear campo `resistances` da API pokemontcg.io, serializar/deserializar no cache JSON e renderizar em `painel_detalhe_carta` com ícone de tipo | Alta | F8 | Baixa | ✅ Concluído | ✓ |
| F29 | FUNC | Botão [Stop] na aba de pesquisa para cancelar a busca em andamento (`QNetworkReply::abort()`) e exibir no grid apenas as imagens já baixadas, sem aguardar o carregamento completo — requer desabilitar o botão Buscar enquanto Stop estiver ativo | Alta | F14 | Média | ✅ Concluído | ✓ |
| F25 | FUNC | Deckbuilder: criar, editar e salvar decks de 60 cartas; validar 4 cópias e energia básica ilimitada; exportar texto | Alta | F6, F8 | Alta | ✅ Concluído | — |
| F25.0.1 | FUNC | Hub de decks: ações `[Duplicar]`, `[Deletar]`, `[Exportar]` por linha — implementar context menu ou botões inline. Spec original do F25 incluía no MVP mas não foi implementado | Média | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.2 | BUG | Abertura duplicada do mesmo deck cria 2 editores conflitantes — `JanelaPrincipal` deve varrer abas existentes por `deck_id` antes de criar nova `AbaDeckbuilder` e focar a existente | Média | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.3 | BUG | `RepositorioDecksSqlite::criar`/`atualizar` chamam `commit()` mesmo após falha de `q.exec()` — adicionar checagem de retorno e `rollback()` em caso de erro | Média | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.4 | BUG | `tema::aviso()` ausente — widgets do F25 (`AbaDeckbuilder::rerenderizar`) usam `#F39C12` hardcoded para amarelo de validade. Adicionar token central `tema::aviso()` e substituir | Baixa | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.5 | BUG | Cores hardcoded em widgets F25 (`#27AE60`, `#DA4453`, `#7F8C8D`, `#3DAEE9`) violam CONTRACT.md §749 — substituir por `tema::positivo()`, `tema::negativo()`, `tema::subTexto()`, `tema::acento()` | Baixa | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.6 | BUG | `IRepositorioDecks::migrar()` viola CONTRACT.md §4.3 (interface com 6 métodos, SHOULD ≤5) e vaza detalhe de infra para domínio. Mover `migrar()` para implementação concreta `RepositorioDecksSqlite` chamada no composition root | Baixa | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.7 | TESTE | 2 testes do spec da `AbaDeckbuilder` ausentes: `popover_quantidadeIgualA4_botaoAdicionarFicaDisabled` e `headerValidade_renderizaCorPorEstado`. Implementar com `QTest::mouseClick` + verificar `isEnabled()` e cor do label | Média | F25 | Baixa | ✅ Concluído | ✓ |
| F25.0.8 | FUNC | Acelerar abertura de deck na 2ª sessão: `prefetchCartasDoDeck` deve ler do `GerenciadorCacheCartas` por `(set_ptcgo, numero)` antes de bater na API. Hoje o cache global salva por `id` da pokemontcg.io e o `prefetchCartasDoDeck` consulta via filtro Lucene `set.ptcgoCode:X number:Y` que sempre vai à API. Adicionar índice secundário ou método `recuperarCartaPorSetNum(set, num)` no `IGerenciadorCache` + popular `m_cartas_resolvidas` ao abrir o deck. Cache global já é compartilhado entre decks (sem duplicação) — falta apenas o lookup local | Média | F25, F4 | Média | ✅ Concluído | ✓ |
| F25.0.9 | FUNC | Tamanho-alvo do deck configurável **por deck** (não global): adicionar coluna `tamanho_alvo INTEGER NOT NULL DEFAULT 60` em `decks`; settings inline no header do `AbaDeckbuilder` (ex: `60 ▾`). Ao alterar para valor ≠ 60, mostrar `QMessageBox::question` "Decks oficiais sempre têm 60 cartas. Confirma o uso de N cartas como alvo deste deck (ex: deck casual, kid pack)?". Persistir por deck. Validar contagem e cor do header contra esse alvo. Não afeta outros decks | Baixa | F25 | Média | ✅ Concluído | ✓ |
| F25.1 | FUNC | Sinergia — motor de sugestões baseado em torneios. Usuário marca 1-3 pivots via checkbox na lista do deck (não-Energia-básica); motor consulta Limitless por `set/numero`, intersecta decks que contêm todos pivots, ranqueia por score ponderado por colocação + filtro de regulação (Standard/Expanded/SemFiltro). Painel lateral colapsável no AbaDeckbuilder com botão "Sinergia ▶". Persistência de pivots em coluna SQLite `pivots`. Spec em `docs/superpowers/specs/2026-04-25-f25-1-sinergia-design.md`, plano em `docs/superpowers/plans/2026-04-25-f25-1-sinergia.md` | Média | F25, F27 | Alta | ✅ Concluído | ✓ |
| F25.2 | FUNC | Importar deck direto do Limitless por URL/ID (`/decks/list/{id}`) — parser HTML em `ImportadorLimitlessHttp`, detecção automática em `AbaDecks::importarTexto` (URL/ID vs PTCGL), 4 testes verdes | Média | F25, F27 | Média | ✅ Concluído | ✓ |
| F25.3 | FUNC | Regra ACE SPEC — só pode haver 1 carta ACE SPEC por deck (somando todas as cartas com subtipo `ACE SPEC`, independente do nome). Capturar `subtipos` no Scrydex (já existente) e estender `ServicoDeckbuilder::tentarAdicionar` + `validar` para bloquear adição quando deck já contém uma ACE SPEC e a nova também é ACE SPEC. UI mostra warning textual ("Limite de 1 carta ACE SPEC por deck"). Também marcar `items_acima_limite` no estado de validação para destacar visualmente. Testes: TDD com 3 casos (adicionar 2ª ACE SPEC bloqueada, validar deck com 2 ACE SPEC marca violação, energia/trainer não-ACE SPEC não conta) | Alta | F25 | Baixa | ✅ Concluído | ✓ |
| F26 | FUNC | Decklist: gerar lista visual do deck e exportar em PDF (textual estilo torneio, QPrintPreviewDialog) | Alta | F25 | Média | ✅ Concluído | ✓ |
| F30 | FUNC | Help interativo: tecla F1 e item de menu "Ajuda" abrem janela com tutorial em duas trilhas paralelas — **Infantil** (linguagem simples, ícones, frases curtas, exemplos com Pokémon famosos como Pikachu, voltada a 6+ anos) e **Adulto** (linguagem formal, terminologia TCG completa, fluxos detalhados de Deckbuilder, busca, importação Limitless, atalhos de teclado). Conteúdo em Markdown ou HTML embutido em `resources/help/` (pt-br por padrão; depende de F31 para outros idiomas). Pré-requisito do F31 só pra prepararem strings tr() | Média | — | Média | ⏳ Pendente | — |
| F31 | FUNC | Internacionalização: tradução completa do app (todos os widgets, mensagens, help) para `pt-br` (atual), `en-INTL` (inglês internacional) e `es-INTL` (espanhol internacional). Toggle no DialogoConfiguracoes ("Idioma: …") + persistência da escolha via QSettings. Usar Qt Linguist (.ts → .qm) e `tr()` em todos os literais visíveis. Fallback pt-br quando string não traduzida | Média | — | Alta | ⏳ Pendente | — |
| F32 | FUNC | Incorporar tema **Breeze Dark/Light** ao app — **embutido**, não carregado do sistema KDE (sem dependência externa em `kvantum`/`QStyleFactory("Breeze")`). Portar paleta + QSS oficial do Breeze para dentro de `resources/temas/` (arquivos `.qss` via QResource); aplicar via `qApp->setStyleSheet(...)` no boot conforme escolha do usuário. Sempre usar Breeze (sem detecção dinâmica do sistema operacional). Toggle Light/Dark/Auto no `DialogoConfiguracoes` (Auto segue `QStyleHints::colorScheme()`). Tokens centrais (`tema::positivo()`, `tema::negativo()`, `tema::aviso()`, `tema::acento()` etc) mapeiam para a paleta Breeze importada. Cores hardcoded continuam proibidas. Roda igual em Windows/macOS/distros não-KDE | Média | — | Média | ⏳ Pendente | — |
| F27 | FUNC | Scraping de torneios no Limitless sem API: busca por nome via `https://limitlesstcg.com/cards/?q=NOME`, extrair `/cards/SET/ID`, obter decklists em `/cards/SET/ID/decklists` via HTTP GET + parser HTML (ver `exemplos/usar busca de torneio sem api.txt`) | Alta | F3 | Média | ✅ Concluído | ✓ |
| T1 | TESTE | Testes unitários com QtTest por módulo (cobertura alvo ≥ 70% em `dominio/` e `servico/`) | Média | F1 | Alta | ⏳ Pendente | — |
| T2 | TESTE | Análise estática: `cppcheck` + `clang-tidy` — executado em 2026-04-24; 0 erros reais no cppcheck, 308 warnings clang-tidy (ver `reports/`) | Média | F1 | Baixa | ✅ Concluído | ✓ |
| T3 | TESTE | Fuzzing de inputs de busca (`afl++` ou `libFuzzer`) — requer instalar `afl-g++` | Média | T1 | Alta | ⏳ Pendente | — |
| T4 | TESTE | Análise dinâmica: AddressSanitizer + UndefinedBehaviorSanitizer via build instrumentado | Alta | F1 | Média | 🟡 Parcial (build OK, execução requer UI) | ⚠ |
| T5 | TESTE | Scanning de dependências (`trivy` / `dependency-check`) — `trivy` ausente, instalar ou usar OSV | Média | F1 | Baixa | 🟡 Parcial (OSV usado como fallback) | ⚠ |
| T6 | TESTE | Teste de API com `hurl` / `ffuf` — ausentes, instalar | Média | F2 | Média | ⏳ Pendente | — |
| T7 | TESTE | Scanning de binário (`checksec`) — executado; **FALHOU**: No PIE, No canary, Partial RELRO | Baixa | F1 | Média | ✅ Concluído | ⚠ (hardening flags faltando) |
| T8 | TESTE | Verificação de secrets — binário `gitleaks` do sistema está corrompido; grep manual em `src/` e `git log` retornou 0 matches | Alta | F1 | Baixa | 🟡 Parcial (fallback manual) | ⚠ |
| T9 | TESTE | Teste de superfície de rede com `nmap` + `strace` (app em execução) | Baixa | F1 | Baixa | ⏳ Pendente | — |
| T10 | TESTE | Revisão SQL injection: 13× `bindValue` detectados, 0 concatenações de input em queries | Média | F4 | Média | ✅ Concluído | ✓ |
| T11 | TESTE | Fuzzing de respostas de rede via servidor mock com payloads malformados | Média | T3 | Alta | ⏳ Pendente | — |
| T12 | TESTE | Busca de CVEs via OSV: OpenSSL 3.5.4 / SQLite 3.50.2 / Qt 6.10.2 — nenhum CVE crítico aberto | Alta | F1 | Baixa | ✅ Concluído | ✓ |
| A1 | AUDIT | Descoberta e modelagem: inventário de 51 arquivos em 4 camadas — executado | Alta | — | Baixa | ✅ Concluído | ✓ |
| A2 | AUDIT | Auditoria de arquitetura: 15 inclusões `apresentacao → infraestrutura` detectadas | Crítica | A1 | Média | ✅ Concluído | ⚠ (violações mapeadas em C1, N1) |
| A3 | AUDIT | UI/UX e acessibilidade: `setToolTip` em 3 arquivos, `setTabOrder` 0×, `setAccessibleName` 0× | Média | A1 | Média | ✅ Concluído | ⚠ (gaps C5/C6/C7) |
| A4 | AUDIT | QA geral C++: build `-Werror` estrito com C++23 — 0 warnings, 0 errors | Alta | A1 | Média | ✅ Concluído | ✓ |
| A5 | AUDIT | Análise estática profunda: `cppcheck --enable=all,inconclusive`, `clang-tidy` bugprone/performance/cppcoreguidelines — 308 warnings | Alta | A4 | Alta | ✅ Concluído | ⚠ (débito técnico) |
| A6 | AUDIT | Cobertura de testes: bloqueado por T1 (sem testes escritos) | Alta | T1 | Alta | ⏳ Pendente | — |
| A7 | AUDIT | Análise de dependências: headers mais incluídos — `tema.h` (9×), `cliente_http.h` (8×), `gerenciador_cache_cartas.h` (8×); sem ciclos reais | Alta | A2 | Alta | ✅ Concluído | ⚠ (acoplamento em `tema.h`) |
| A8 | AUDIT | Consistência `.h` vs `.cpp`: 0 inconsistências reais (4 suspeitas eram signals Qt sem impl esperada) | Média | A1 | Média | ✅ Concluído | ✓ |
| A9 | AUDIT | Análise arquitetural geral: arquivos grandes — `tema.cpp` 428L, `painel_detalhe_carta.cpp` 379L (21 métodos), `janela_principal.cpp` 254L (22 métodos), `grid_cartas.cpp` 290L (19 métodos) | Alta | A2, A7 | Alta | ✅ Concluído | ⚠ (god modules mapeados) |
| A10 | AUDIT | Relatório final de auditoria consolidado em `reports/auditoria_final.md` — score médio 61/100 | Crítica | A3–A9 | Alta | ✅ Concluído | ✓ |
| C1 | CONTRATO | **Violação DIP**: `apresentacao/` inclui diretamente `infraestrutura/` em 15 pontos (4 em `janela_principal.h/cpp`, 2 em cada um de `aba_carta.h`, `aba_pesquisa.h`, `grid_cartas.h`, `painel_detalhe_carta.h`, 1 em `dialogo_configuracoes.h`). Deve depender apenas de `servico/` e `dominio/` via interfaces | Crítica | — | Alta | ✅ Concluído | ✓ |
| C2 | CONTRATO | Faltam interfaces: criar `IClienteHttp` e `IGerenciadorCache` em `dominio/interfaces/` | Alta | — | Alta | ✅ Concluído | ✓ |
| C3 | CONTRATO | Funções acima de 40 linhas: `tema.cpp::gerarQss()` (270L), `painel_detalhe_carta.cpp::exibirCarta()` (158L), `aba_pesquisa.cpp::configurarLayout()` (75L), `aba_pesquisa.cpp::aplicarFiltros()` (60L), `janela_principal.cpp::configurarUI()` (54L) | Média | — | Média | ✅ Concluído | ✓ |
| C4 | CONTRATO | Magic numbers (82× no clang-tidy): `260×360`, `36`, `16/14` — extrair para `constexpr` nomeadas | Baixa | — | Baixa | ✅ Concluído | ✓ |
| C5 | CONTRATO | Tooltips ausentes nos chips de filtro (ex, mega, gx, v, single) e campo/botão de busca | Alta | — | Baixa | ✅ Concluído | ✓ |
| C6 | CONTRATO | Imagens no `GridCartas` sem `setAccessibleName()` descritivo | Média | — | Baixa | ✅ Concluído | ✓ |
| C7 | CONTRATO | `setTabOrder()` ausente em `apresentacao/` — navegação por teclado indefinida | Média | — | Baixa | ✅ Concluído | ✓ |
| C8 | CONTRATO | Requests > 3s sem cancelamento: adicionar `abort()`/timeout configurável no `ClienteHttp` via serviço | Média | C2 | Média | ✅ Concluído | ✓ |
| N1 | BUG | `janela_principal.h:3-7` inclui 4 headers concretos de `infraestrutura/` como membros por valor → cascata de acoplamento de compilação para todo dependente | Alta | C2 | Média | ✅ Concluído | ✓ |
| N2 | BUG | `src/servico/CMakeLists.txt` linka `infraestrutura` → viola DIP na configuração de build | Alta | C2 | Baixa | ✅ Concluído | ✓ |
| N3 | BUG | Em `janela_principal.h:43-45`, `m_cache` e `m_gerenciador_chaves` são raw pointers `new` sem parent Qt e sem `unique_ptr` → memory leak confirmado ao fechar a janela | Alta | — | Baixa | ✅ Concluído | ✓ |
| N4 | BUG | Em `gerenciador_chaves.cpp:112-117, 160-165`, retornos de `EVP_EncryptInit_ex` / `EVP_EncryptUpdate` / `EVP_EncryptFinal_ex` (e análogos de decrypt) são ignorados → falha criptográfica silenciosa pode gerar payload truncado | Alta | — | Baixa | ✅ Concluído | ✓ |
| N5 | BUG | Em `cliente_http.h:24`, `QNetworkAccessManager` é membro por valor; `ClienteHttp` é raw pointer sem controle de lifetime claro → replies em vôo na destruição causam UB | Alta | N3 | Média | ✅ Concluído | ✓ |
| N6 | BUG | Em `gerenciador_cache_cartas.cpp:80-125`, `cartaParaJson`/`cartaDeJson` **omitem `habilidades`** → carta com Abilities servida do cache aparece sem habilidades. Bug funcional real | Alta | — | Baixa | ✅ Concluído | ✓ |
| N7 | BUG | `janela_principal.cpp:165-167` e `tela_inicial.cpp:29,34` usam `setStyleSheet()` com cores hardcoded (`#e74c3c`, `color:white`) — violam §7.4 e §13.1 do contrato | Média | — | Baixa | ✅ Concluído | ✓ |
| N8 | BUG | Em `grid_cartas.cpp:172-173, 241-285`, contadores `m_imagens_total` / `m_imagens_carregadas` podem dessincronizar ao trocar busca durante carregamento → `esconderCarregando()` chamado prematuramente ou nunca | Alta | — | Baixa | ✅ Concluído | ✓ |
| N9 | BUG | Em `repositorio_resultados_limitless.cpp:79-113`, até 20 GETs paralelos disparados sem limite de concorrência | Média | — | Média | ✅ Concluído | ✓ |
| N10 | BUG | **CRÍTICO** — Em `painel_detalhe_carta.cpp:307` e `grid_cartas.cpp:259`, lambdas de callback de rede capturam `this` sem `QPointer`. Fechar a aba durante carregamento → UB/crash. Usar `QPointer<ClasseWidget>` e verificar antes de desreferenciar | Crítica | — | Baixa | ✅ Concluído | ✓ |
| N11 | BUG | **CRÍTICO** — Em `gerenciador_cache_cartas.cpp:75-77`, `QPixmap::loadFromData()` pode retornar `false` (dados corrompidos), mas o pixmap nulo é devolvido em `optional` sem validação. Chamador (`painel_detalhe_carta.cpp:281`) pinta `QPixmap` vazio sem tentar re-download | Crítica | — | Baixa | ✅ Concluído | ✓ |
| N12 | BUG | Em `aba_pesquisa.cpp:185-211`, botão "Buscar" não é desabilitado durante request; cliques repetidos → sobreposição de callbacks, 1ª resposta pode sobrescrever 2ª. Também falta debounce | Alta | — | Baixa | ✅ Concluído | ✓ |
| H1 | AUDIT | Hardening do binário: adicionar ao CMake `-fstack-protector-strong -fPIE -pie -Wl,-z,relro,-z,now` para resolver No PIE / No canary / Partial RELRO detectados pelo `checksec` | Alta | — | Baixa | ✅ Concluído | ✓ |
| N13 | BUG | `tema.cpp::gerarQss()` helpers passam 9 args para `QString::arg()` mas cada fragmento CSS usa só um subconjunto dos `%1-%9` → Qt emite `"argument(s) missing"` a cada troca de tema. Renumerar placeholders em cada helper para usar apenas os args necessários | Baixa | — | Baixa | ✅ Concluído | ✓ |
| N14 | BUG | Botões sem feedback visual ao serem clicados (UX/UI): Configurações, Buscar, Stop, e chips de filtro EX/Mega/GX/V/VMAX/Single Prizer. Adicionar pseudo-classes QSS `:hover` e `:pressed` (e `:checked` para chips toggleáveis) com cor/borda distintas no `tema::gerarQss()` para os seletores `QPushButton#primary`, `#danger`, `#chip`, `#themeBtn` — comportamento já existe em alguns mas é sutil demais ou inexistente. Validar com `QTest::mouseClick` que `state` muda visualmente | Média | — | Baixa | ✅ Concluído | ✓ |
| N15 | BUG | Limite de 4 por canonical-name não é enforcado em **importação** (PTCGL paste e Limitless URL). `ServicoDeckbuilder::tentarAdicionar` checa `totalPorNome` mas o fluxo de import bypassa esse caminho. Confirmado em deck do usuário com `Meowth V` × 2 + `Meowth` × 3 = 5 Meowth canonical (viola regra). Fix: `AbaDecks::importarTexto` roda `validar()` pós-parse e mostra `QMessageBox::question` com a lista de violações; usuário pode cancelar ou prosseguir ciente. Cobre os 2 caminhos (Limitless URL + PTCGL paste). | Alta | F25 | Baixa | ✅ Concluído | ✓ |
