# Contribuindo / Contributing

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

---

## Português

### Como contribuir

1. Abra uma *issue* descrevendo o bug ou a funcionalidade desejada
2. Aguarde discussão/aprovação antes de abrir um PR
3. Fork o repositório e crie um branch: `git checkout -b feat/minha-funcionalidade`
4. Siga os padrões de código abaixo
5. Faça commit com mensagens claras em português ou inglês
6. Abra um Pull Request com descrição detalhada

### Padrões de código

- **Linguagem:** C++23, Qt6
- **Build:** CMake 3.16+
- **Nomes:** snake_case para variáveis/funções, PascalCase para classes
- **Namespaces:** `dominio`, `infraestrutura`, `servico`, `apresentacao`
- **Prefixo de membros:** `m_` (ex: `m_cliente_http`)
- **Arquivos:** sempre em português (ex: `gerenciador_cache.cpp`)
- **Sem estilos hardcoded:** usar tokens de `tema::` para cores

### Arquitetura (4 camadas)

```
apresentacao → servico → dominio ← infraestrutura
```

`apresentacao` depende de `servico`. `servico` depende de `dominio`. `infraestrutura` implementa as interfaces de `dominio`. Nenhuma dependência volta (DIP).

### Contato

DragonDRV — petrinhu@yahoo.com.br

---

## English

### How to contribute

1. Open an *issue* describing the bug or feature request
2. Wait for discussion/approval before opening a PR
3. Fork the repository and create a branch: `git checkout -b feat/my-feature`
4. Follow the coding standards below
5. Commit with clear messages in Portuguese or English
6. Open a Pull Request with a detailed description

### Coding standards

- **Language:** C++23, Qt6
- **Build:** CMake 3.16+
- **Naming:** snake_case for variables/functions, PascalCase for classes
- **Namespaces:** `dominio`, `infraestrutura`, `servico`, `apresentacao`
- **Member prefix:** `m_` (e.g., `m_cliente_http`)
- **Files:** named in Portuguese (e.g., `gerenciador_cache.cpp`)
- **No hardcoded styles:** use `tema::` color tokens

### Architecture (4 layers)

```
apresentacao → servico → dominio ← infraestrutura
```

`apresentacao` depends on `servico`. `servico` depends on `dominio`. `infraestrutura` implements `dominio` interfaces. No dependency flows back (DIP).

### Contact

DragonDRV — petrinhu@yahoo.com.br
