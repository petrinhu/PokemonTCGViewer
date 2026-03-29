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

## Testes e Qualidade

| # | Descrição | Prioridade | Status |
|---|-----------|-----------|--------|
| T1 | Testes unitários com QtTest por módulo | MÉDIA | ❌ |
| T2 | Análise estática: cppcheck `--enable=security` + clang-tidy com checks de segurança | MÉDIA | ❌ |
| T3 | Fuzzing de inputs de busca de cartas (afl++ ou libFuzzer) | MÉDIA | ❌ |
| T4 | Análise dinâmica de memória: AddressSanitizer (ASan) + UndefinedBehaviorSanitizer (UBSan) | ALTA | ❌ |
| T5 | Scanning de dependências: trivy ou dependency-check | MÉDIA | ❌ |
| T6 | Teste de API com hurl ou ffuf (TCGdex, Scrydex, Limitless) | MÉDIA | ❌ |
| T7 | Scanning de binário Qt: ghidra headless ou radare2 | BAIXA | ❌ |
| T8 | Verificação de secrets no repositório: gitleaks ou trufflehog | ALTA | ❌ |
| T9 | Teste de rede automatizado: nmap | BAIXA | ❌ |
| T10 | Teste de SQL injection no SQLite: sqlmap (se aplicável) | MÉDIA | ❌ |
| T11 | Fuzzing de protocolos de rede com afl++ ou libFuzzer | MÉDIA | ❌ |
| 7.5 | Auditoria final (cobertura, acoplamento, UX) | BAIXA | ❌ |
