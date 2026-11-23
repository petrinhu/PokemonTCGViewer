# PokemonTCGViewer: guia para agentes

Aplicativo desktop **C++23 / Qt6** para visualização e pesquisa de cartas do Pokémon TCG.

| Camada | Tecnologia |
| :--- | :--- |
| Linguagem | C++23 (GCC 13+ / Clang 16+) |
| Framework UI | Qt 6.5+ (testado com 6.11.1) |
| Build | CMake 3.16+ |
| Criptografia | OpenSSL (AES-256 para secrets locais) |
| Persistência | SQLite via QSqlQuery com `bindValue()` |
| APIs externas | pokemontcg.io, Limitless TCG |

## Comandos

- Build estrito: `cmake -B build -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON`

## Documentos canônicos

Cada arquivo abaixo é **autossuficiente** e não referencia os demais (hub-and-spoke, L-73).

- [README.md](README.md): visão geral pública, requisitos e build
- [CONTRACT.md](CONTRACT.md): padrões mandatórios (RFC 2119: MUST / SHOULD / MAY), arquitetura, naming, segurança; consulte antes de modificar código
- [TESTES.md](TESTES.md): procedimentos de teste, qualidade e auditoria (T1–T12 · A1–A10)
- [TODO.md](TODO.md): tabela consolidada de pendências, testes, auditoria e conformidade
- [CHANGELOG.md](CHANGELOG.md): histórico de mudanças
- [CONTRIBUTING.md](CONTRIBUTING.md): como contribuir

## Memória persistente

O diretório `~/.claude/projects/.../memory/` contém memórias tipadas (user/feedback/project/reference): consulte a cada nova sessão.

## Leis do projeto

Leia [`GODS_LAWS.md`](GODS_LAWS.md) antes de agir. `L-NN` sem prefixo é lei global.

| Lei | Gatilho: dispara quando você vai... |
|---|---|
| [PK-01](GODS_LAWS.md#pk-01) | criar arquivo ou classe, escrever include, ou ligar uma camada a outra |
| [PK-02](GODS_LAWS.md#pk-02) | responder, escrever commit ou comentário, ou nomear símbolo de código |

## Pendências

A tabela de pendências e planejamento do projeto está em `TODO.md` na raiz (arquivo canônico, padrão 9 colunas ordenado por execução — a coluna **Onda** marca passos paralelizáveis). Dossiê de auditoria em `docs/auditoria/` (última: 2026-06-05).
