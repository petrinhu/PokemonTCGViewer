---
name: i18n_check
description: Varredura on-demand por strings hardcoded em src/apresentacao/ que não estão envolvidas em tr(). Complementa o hook PostToolUse (que só dispara em mutações) cobrindo auditorias, refatorações e revisões de código onde nada está sendo modificado. Invocável pelo usuário com /i18n_check, ou pelo agente quando fizer audit/refactor da camada apresentacao.
---

# i18n_check

Skill para auditar a camada de apresentação por **strings literais visíveis ao usuário sem `tr()`**. Cobre o gap entre o hook automático (que só dispara em Edit/Write) e revisões puramente leitura (audit, refactor planning, code review).

## Quando invocar

**Auto (sem o usuário pedir):**
- Antes de iniciar refactor de qualquer arquivo em `src/apresentacao/`.
- Durante audit técnica que toque a camada apresentacao.
- Ao revisar PR/diff que mexe em widgets.
- Ao adicionar feature nova que cria widgets.

**On-demand (usuário invoca `/i18n_check`):**
- Sem argumento → varredura completa de `src/apresentacao/**/*.{cpp,h}`.
- Argumento `<arquivo>` → varredura limitada a um arquivo específico.
- Argumento `<diretório>` → varredura recursiva limitada.

## Argumentos

- (vazio) → escopo `src/apresentacao/` inteiro
- `<path>` → arquivo ou diretório específico (relativo à raiz do projeto)
- `--fix` → para cada violation, sugerir o `Edit` exato (não aplica automaticamente sem confirmação)
- `--no-todo` → não atualizar TODO.md, apenas relatar

## Procedimento

### Passo 1 — Varredura

Reusar o detector do hook (mesmos padrões, mesma BLACKLIST) via:

```bash
python3 .claude/hooks/i18n_enforce.py --scan <path>
```

Se o hook ainda não tem modo `--scan`, executar inline:

```bash
python3 -c "
import sys; sys.path.insert(0, '.claude/hooks')
from i18n_enforce import detectar_em_arquivo, vale_a_pena
from pathlib import Path
import re

ROOT = Path('.').resolve()
escopo = sys.argv[1] if len(sys.argv) > 1 else 'src/apresentacao'
alvos = [p for p in (ROOT / escopo).rglob('*') if p.suffix in ('.cpp', '.h')]
total = 0
for p in alvos:
    rel = str(p.relative_to(ROOT))
    if not rel.startswith('src/apresentacao/'): continue
    conteudo = p.read_text(encoding='utf-8', errors='ignore')
    vs = detectar_em_arquivo(rel, conteudo)
    for v in vs:
        print(f\"{v['arquivo']}:{v['linha']}: {v['texto'][:60]}\")
        total += 1
print(f'\\n=== TOTAL: {total} violations ===')
" "$1"
```

### Passo 2 — Relatório ao usuário

Apresentar tabela:

```
| Arquivo | Linha | Texto | Padrão |
|---|---|---|---|
| src/apresentacao/widgets/aba_x.cpp | 42 | "Salvar" | setText |
```

Se zero violations: confirmar "i18n OK em `<escopo>`" e parar.

### Passo 3 — Atualização da TODO

Para cada violation nova (não duplicar marker existente):
- Adicionar linha `PEND-i18n` à TODO.md no formato do hook (idempotente por marker `PEND-i18n-<arquivo>-L<linha>-<texto[:30]>`).
- Pular se `--no-todo`.

### Passo 4 — Correção (opcional, com `--fix`)

Para cada violation, sugerir o Edit exato:

```cpp
// antes
label->setText("Salvar");
// depois
label->setText(tr("Salvar"));
```

E apresentar a sequência completa para o usuário aprovar:
1. Edit do `.cpp` para envolver em `tr()`
2. Adicionar string em `i18n/traducoes_{en,ja_JP,de_DE,fr_FR,es_419,es_ES}.json`
3. Rodar `python3 tools/i18n/aplicar_traducao.py <locale>` para cada um
4. Build STRICT_BUILD para validar

**Nunca aplicar `--fix` sem o usuário confirmar a tradução de cada locale** — traduções erradas se propagam.

## Falsos positivos

Se a varredura reportar uma string que NÃO deve ser traduzida (chave QSettings, URL, identificador interno), envolver em `QStringLiteral("...")` em vez de `tr("...")`. O hook e a skill ignoram `QStringLiteral`.

Exemplos legítimos de strings que ficam fora de `tr()`:
- Chaves de configuração: `cfg::IDIOMA`, `Ajuda/modo`
- Nomes de objeto Qt: `setObjectName("primary")`
- URLs e paths: `qrc:/...`, `https://...`
- Marcas próprias do produto: `"PokemonTCGViewer"`, `"Limitless TCG"`
- Tokens de tema/QSS

## Integração com o hook

A skill e o hook compartilham lógica de detecção (mesmos padrões em `.claude/hooks/i18n_enforce.py`). A diferença:

| Aspecto | Hook | Skill |
|---|---|---|
| Disparo | automático (PostToolUse) | manual (`/i18n_check`) ou agente decide |
| Escopo | só o arquivo recém-editado | qualquer escopo |
| Cobre código intocado? | não | sim |
| Atualiza TODO? | sempre | sim, salvo `--no-todo` |
| Aplica fix? | nunca | só com `--fix` + confirmação |

## Memória relacionada

- `feedback_i18n_enforce.md` — regra absoluta da camada apresentacao + fluxo completo de tradução. Consultar SEMPRE antes de aplicar correções.

## Notas

- pt-br é a linguagem source canônica. Toda string em `<source>` do `.ts` é em português brasileiro.
- 6 locales obrigatórios: `en`, `ja_JP`, `de_DE`, `fr_FR`, `es_419`, `es_ES`.
- O help longo (HTML) usa fluxo separado via `tools/i18n/help_traducoes_*.py`. A skill só varre código C++/H, não conteúdo HTML do help.
