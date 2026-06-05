# PokemonTCGViewer — Guia para Agentes

Aplicativo desktop **C++23 / Qt6** para visualização e pesquisa de cartas do Pokémon TCG.

## Documentos canônicos

Cada arquivo abaixo é **autossuficiente**; este `CLAUDE.md` é o único lugar onde eles se referenciam mutuamente (hub sem cross-refs).

- [README.md](README.md) — visão geral pública, requisitos e build
- [CONTRACT.md](CONTRACT.md) — padrões mandatórios (RFC 2119: MUST / SHOULD / MAY), arquitetura, naming, segurança
- [TESTES.md](TESTES.md) — procedimentos de teste, qualidade e auditoria (T1–T12 · A1–A10)
- [TODO.md](TODO.md) — tabela consolidada de pendências, testes, auditoria e conformidade
- [CHANGELOG.md](CHANGELOG.md) — histórico de mudanças
- [CONTRIBUTING.md](CONTRIBUTING.md) — como contribuir

## Pendências

A tabela de pendências e planejamento do projeto está em `TODO.md` na raiz (arquivo canônico, padrão 9 colunas ordenado por execução — a coluna **Onda** marca passos paralelizáveis). Dossiê de auditoria em `docs/auditoria/` (última: 2026-06-05).

## Stack

| Camada | Tecnologia |
| :--- | :--- |
| Linguagem | C++23 (GCC 13+ / Clang 16+) |
| Framework UI | Qt 6.5+ (testado com 6.11.1) |
| Build | CMake 3.16+ |
| Criptografia | OpenSSL (AES-256 para secrets locais) |
| Persistência | SQLite via QSqlQuery com `bindValue()` |
| APIs externas | pokemontcg.io, Limitless TCG |

## Arquitetura em 4 camadas

```
apresentacao  →  servico  →  dominio  ←  infraestrutura
```

- `dominio/`: entidades puras e interfaces, sem dependências de UI/rede/SQL
- `servico/`: casos de uso, orquestração (depende de `dominio/`)
- `infraestrutura/`: implementa interfaces de `dominio/` (HTTP, SQLite, crypto)
- `apresentacao/`: widgets Qt (deve depender apenas de `servico/` e `dominio/`)

## Convenções rápidas

- **Idioma**: pt-br em todas as respostas, commits, comentários, símbolos de código (nomes de classes em português)
- **Acentuação**: obrigatória e completa (`não`, `método`, `índice`)
- **Commits**: Conventional Commits (`feat:`, `fix:`, `refactor:`, `chore:`, `docs:`, `test:`, `perf:`)
- **Build estrito**: `cmake -B build -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON`
- **Testes/auditoria**: consultar procedimentos em `TESTES.md`
- **Regras mandatórias**: consultar `CONTRACT.md` antes de modificar código

## Memória persistente

O diretório `~/.claude/projects/.../memory/` contém memórias tipadas (user/feedback/project/reference) que devem ser consultadas a cada nova sessão.
