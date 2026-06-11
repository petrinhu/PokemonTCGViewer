# PokemonTCGViewer

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

---

## Português

Aplicativo desktop para visualização e pesquisa de cartas do Pokémon TCG, desenvolvido em **C++23 / Qt6**.

### Funcionalidades

- Pesquisa de cartas por nome com filtros por subtipo (EX, Mega, GX, V/VMAX, Single Prizer)
- Exibição detalhada: HP, tipo (com ícones), habilidades, ataques, VSTAR Power, GX Attack
- Resultados de torneios competitivos via Limitless TCG
- Cache local SQLite com criptografia AES-256 para chaves de API
- Tema Breeze Light / Dark / Auto com troca em tempo real
- Suporte a múltiplas abas

### Fontes de dados

| API | Dados |
|-----|-------|
| [pokemontcg.io](https://pokemontcg.io) | Cartas, sets, habilidades, ataques |
| [Limitless TCG](https://limitlesstcg.com) | Resultados de torneios (scraping quando sem API) |

### Requisitos

- Qt 6.5+ (testado com 6.10.2)
- CMake 3.16+
- Compilador C++23 (GCC 13+ / Clang 16+)
- OpenSSL (para HTTPS e AES-256)

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/PokemonTCGViewer

# Build estrito (para auditoria/CI):
cmake -B build_strict -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON
cmake --build build_strict -j$(nproc)
```

### Arquitetura

```
src/
├── dominio/        # Entidades e interfaces (puro C++, sem Qt/UI/rede/SQL)
├── servico/        # Casos de uso e regras de negócio (depende de dominio)
├── infraestrutura/ # HTTP, SQLite, cache, criptografia (implementa interfaces de dominio)
└── apresentacao/   # UI Qt6 (depende apenas de servico e dominio)
```

### Documentos

Todos os documentos são autossuficientes; este README é o hub.

| Arquivo | Propósito |
| :--- | :--- |
| [CLAUDE.md](CLAUDE.md) | Guia rápido para agentes de IA |
| [CONTRACT.md](CONTRACT.md) | Padrões mandatórios (MUST/SHOULD), arquitetura, segurança |
| [TESTES.md](TESTES.md) | Procedimentos completos de teste e auditoria (T1–T12 · A1–A10) |
| [TODO.md](TODO.md) | Tabela consolidada de pendências |
| [CHANGELOG.md](CHANGELOG.md) | Histórico de mudanças |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Como contribuir |

### Créditos

- Indicators visuais (`resources/temas/svgs/*.svg`) inspirados no projeto KDE
  [breeze-icons](https://invent.kde.org/frameworks/breeze-icons) — LGPL-3.0
  (ver `LICENSES/breeze-icons-LGPL-3.0.txt`).
- Fonte tipográfica: [Inter](https://rsms.me/inter/) — SIL Open Font License 1.1.

### Licença

[GNU Affero General Public License v3.0](LICENSE): copyleft forte; uso comercial permitido, obriga disponibilizar o fonte.

**Autor:** DragonDRV <petrinhu@yahoo.com.br>

---

## English

Desktop application for browsing and searching Pokémon TCG cards, built with **C++23 / Qt6**.

### Features

- Card search by name with subtype filters (EX, Mega, GX, V/VMAX, Single Prizer)
- Detailed view: HP, type (with icons), abilities, attacks, VSTAR Power, GX Attack
- Competitive tournament results via Limitless TCG
- Local SQLite cache with AES-256 encryption for API keys
- Breeze Light / Dark / Auto theme with live switching
- Multi-tab support

### Data Sources

| API | Data |
|-----|------|
| [pokemontcg.io](https://pokemontcg.io) | Cards, sets, abilities, attacks |
| [Limitless TCG](https://limitlesstcg.com) | Tournament results (scraping when no API) |

### Requirements

- Qt 6.5+ (tested with 6.10.2)
- CMake 3.16+
- C++23 compiler (GCC 13+ / Clang 16+)
- OpenSSL (for HTTPS and AES-256)

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/PokemonTCGViewer

# Strict build (for audit/CI):
cmake -B build_strict -DCMAKE_BUILD_TYPE=Debug -DSTRICT_BUILD=ON
cmake --build build_strict -j$(nproc)
```

### Architecture

```
src/
├── dominio/        # Domain entities and interfaces (pure C++, no Qt/UI/network/SQL)
├── servico/        # Use cases and business rules (depends on dominio)
├── infraestrutura/ # HTTP, SQLite, cache, encryption (implements dominio interfaces)
└── apresentacao/   # Qt6 UI (depends only on servico and dominio)
```

### Documents

All documents are self-contained; this README is the hub.

| File | Purpose |
| :--- | :--- |
| [CLAUDE.md](CLAUDE.md) | Quick guide for AI agents |
| [CONTRACT.md](CONTRACT.md) | Mandatory standards (MUST/SHOULD), architecture, security |
| [TESTES.md](TESTES.md) | Complete testing and audit procedures (T1–T12 · A1–A10) |
| [TODO.md](TODO.md) | Consolidated planning table |
| [CHANGELOG.md](CHANGELOG.md) | Change history |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Contribution guide |

### Credits

- Visual indicators (`resources/temas/svgs/*.svg`) inspired by the KDE
  [breeze-icons](https://invent.kde.org/frameworks/breeze-icons) project — LGPL-3.0
  (see `LICENSES/breeze-icons-LGPL-3.0.txt`).
- Typography: [Inter](https://rsms.me/inter/) — SIL Open Font License 1.1.

### License

[GNU Affero General Public License v3.0](LICENSE). Copyleft forte; uso comercial permitido, mas o fonte deve ser disponibilizado.

**Author:** DragonDRV <petrinhu@yahoo.com.br>
