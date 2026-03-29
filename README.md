# PokemonTCGViewer

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

---

## Português

Aplicativo desktop para visualização e pesquisa de cartas do Pokémon TCG, desenvolvido em **C++20 / Qt6**.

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
| [TCGdex](https://tcgdex.net) | Cartas, sets, habilidades, ataques |
| [Scrydex](https://scrydex.com) | Dados complementares |
| [Limitless TCG](https://limitlesstcg.com) | Resultados de torneios |

### Requisitos

- Qt 6.5+
- CMake 3.16+
- Compilador C++20 (GCC 12+ / Clang 15+)
- OpenSSL (para HTTPS)

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/PokemonTCGViewer
```

### Arquitetura

```
src/
├── dominio/        # Entidades e interfaces (puro C++)
├── infraestrutura/ # HTTP, SQLite, cache, criptografia, repositórios
├── servico/        # Casos de uso e regras de negócio
└── apresentacao/   # UI Qt6 (janelas, widgets, tema)
```

### Licença

[PolyForm Noncommercial 1.0.0](LICENSE) — uso pessoal e não-comercial apenas.

**Autor:** DragonDRV <petrinhu@yahoo.com.br>

---

## English

Desktop application for browsing and searching Pokémon TCG cards, built with **C++20 / Qt6**.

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
| [TCGdex](https://tcgdex.net) | Cards, sets, abilities, attacks |
| [Scrydex](https://scrydex.com) | Supplementary card data |
| [Limitless TCG](https://limitlesstcg.com) | Tournament results |

### Requirements

- Qt 6.5+
- CMake 3.16+
- C++20 compiler (GCC 12+ / Clang 15+)
- OpenSSL (for HTTPS)

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/PokemonTCGViewer
```

### Architecture

```
src/
├── dominio/        # Domain entities and interfaces (pure C++)
├── infraestrutura/ # HTTP, SQLite, cache, encryption, repositories
├── servico/        # Use cases and business rules
└── apresentacao/   # Qt6 UI (windows, widgets, theme)
```

### License

[PolyForm Noncommercial 1.0.0](LICENSE) — personal and non-commercial use only.

**Author:** DragonDRV <petrinhu@yahoo.com.br>
