# GODS_LAWS.md: PokemonTCGViewer

> Ordens do líder para este projeto. Cada lei tem um gatilho, conferido no momento da ação.

## Protocolo de uso

1. Antes de agir, confira o índice de gatilhos do `CLAUDE.md` deste projeto; se um gatilho casa, leia a lei inteira antes do primeiro comando.
2. Siga o protocolo de uso do `~/.claude/GODS_LAWS.md`. No que este arquivo silencia, vale a lei global; `L-NN` sem prefixo é lei global e `PK-NN` é lei daqui.

---

## PK-01

**Data:** regra permanente.

Mantenha as 4 camadas, com dependência só no sentido abaixo:

```
apresentacao  →  servico  →  dominio  ←  infraestrutura
```

- `dominio/`: entidades puras e interfaces, sem dependências de UI, rede ou SQL.
- `servico/`: casos de uso e orquestração, dependendo de `dominio/`.
- `infraestrutura/`: implementa as interfaces de `dominio/` (HTTP, SQLite, crypto).
- `apresentacao/`: widgets Qt, dependendo apenas de `servico/` e `dominio/`.

## PK-02

**Data:** regra permanente.

Escreva em pt-br, com acentuação obrigatória e completa (`não`, `método`, `índice`), as respostas, os commits, os comentários e os símbolos de código: os nomes de classes são em português.
