#!/usr/bin/env python3
"""F31 enforce hook — PostToolUse em Edit/Write/MultiEdit em
src/apresentacao/**/*.{cpp,h}.

Comportamento:
- Detecta strings hardcoded em padrões conhecidos sem `tr()`.
- NÃO bloqueia. Emite system reminder informativo.
- Adiciona pendência detalhada à TODO.md (linha PEND-i18n-N) com:
    * caminho relativo do arquivo
    * número da linha
    * texto da string (truncado a 60 chars se longo)
    * locale alvo (todos os 6: en, ja_JP, de_DE, fr_FR, es_419, es_ES)

Lê input JSON via stdin (PostToolUse hook contract):
    { "tool_name": str, "tool_input": {...}, "tool_response": {...} }

Exit codes:
    0 = sem warning (ou warning emitido)
    Não há código de bloqueio (auto mode prefere ação)."""
import json
import os
import re
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TODO = ROOT / "TODO.md"

PADROES = [
    re.compile(r'(\bsetText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetPlaceholderText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetToolTip\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetWindowTitle\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\baddAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bnew QPushButton\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QLabel\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    # Helpers locais que constroem widgets (lambdas/funções que recebem
    # uma string e internamente fazem `new QPushButton(label, ...)` ou
    # análogos). Pega `criar...(` / `add...Chip(` / `criar...Botao(` etc.
    # Heurística: começa com `criar`/`adicionar`/`add`/`make`, primeira
    # arg é literal "...".  Cobre o gap detectado em F34.1 (criarChip).
    re.compile(
        r'(\b(?:criar|adicionar|add|make)\w*\(\s*)'
        r'"([^"\\]*(?:\\.[^"\\]*)*)"'
    ),
]

BLACKLIST = {
    # Marcadores e símbolos puros
    "", "  ", "...", "…", "—", "▶", "⟳", "−", "🔍", "×",
    "%1", "%2", "%n", "  %1  ",
    # Identificadores QSS (objectName) — não user-facing
    "OK", "primary", "danger", "chip", "reload", "splashSearch",
    "secondary", "themeBtn",
    # Nomes próprios e marcas (TPCi mantém idênticos em todos locales)
    "PokemonTCGViewer", "Limitless TCG", "TCG", "VGC",
    "TCGdex", "Scrydex", "pokemontcg.io",
    # Mecânicas TCG oficiais — TPCi mantém idênticas em todos os locales,
    # logo aparições isoladas (label de chip, badge de subtipo) NÃO precisam
    # de tr(). Se aparecerem dentro de uma frase maior, o regex captura o
    # bloco completo (frase) e ele NÃO está nesta lista — aí o warning vale.
    "EX", "ex", "Mega", "GX", "V", "VMAX", "VSTAR",
    "V/VMAX", "V / VMAX", "VSTAR/VMAX", "Single Prize", "Single Prizer",
    "ACE SPEC", "ACE-SPEC", "Tera", "Tera Type",
    "Pokémon ex", "Pokémon V", "Pokémon VMAX", "Pokémon VSTAR",
}


def vale_a_pena(s: str) -> bool:
    s = s.strip()
    if not s or s in BLACKLIST or len(s) < 2:
        return False
    if any(s.startswith(p) for p in (
        "qrc:/", "http", ":/", "/", "./",
        "color:", "background:", "font-", "padding:",
    )):
        return False
    if re.fullmatch(r'(Ctrl|Alt|Shift|Meta)(\+\w+)*', s):
        return False
    return True


def detectar_em_arquivo(rel_path: str, conteudo: str) -> list[dict]:
    """Retorna lista de violations: {arquivo, linha, texto, snippet}."""
    violations = []
    for n_linha, linha in enumerate(conteudo.split("\n"), 1):
        # Pula linhas de comentário óbvias
        if linha.lstrip().startswith("//"):
            continue
        for pat in PADROES:
            for m in pat.finditer(linha):
                texto = m.group(2)
                if not vale_a_pena(texto):
                    continue
                # Pula se já dentro de tr( visivelmente
                # Heurística: se "tr(" aparece imediatamente antes do match no contexto
                start = m.start()
                contexto_antes = linha[max(0, start - 20):start]
                if "tr(" in contexto_antes:
                    continue
                violations.append({
                    "arquivo": rel_path,
                    "linha": n_linha,
                    "texto": texto,
                    "snippet": linha.strip()[:120],
                })
    return violations


def adicionar_ao_todo(violations: list[dict]):
    """Adiciona linhas PEND-i18n-N ao final do TODO.md.
    Idempotente: pula se já existir entrada para mesmo arquivo+linha+texto."""
    if not violations or not TODO.exists():
        return 0

    conteudo_atual = TODO.read_text(encoding="utf-8")
    timestamp = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M")
    novas = []
    for v in violations:
        marker = f"PEND-i18n-{v['arquivo']}-L{v['linha']}-{v['texto'][:30]}"
        # Idempotência por marker
        if marker in conteudo_atual:
            continue
        texto_curto = v['texto'][:60] + ("…" if len(v['texto']) > 60 else "")
        linha_md = (
            f"| PEND-i18n | I18N | "
            f"**Modificar string hardcoded em `{v['arquivo']}:{v['linha']}`** — "
            f"texto: `\"{texto_curto}\"`. Envolver em `tr()` + adicionar tradução em "
            f"todos os 6 locales (`i18n/traducoes_{{en,ja_JP,de_DE,fr_FR,es_419,es_ES}}.json`) + "
            f"rodar `python3 tools/i18n/aplicar_traducao.py <locale>` para cada um. "
            f"Snippet: `{v['snippet']}`. Marker: `{marker}` "
            f"(detectado pelo hook em {timestamp}). | Alta | — | Baixa | ⏳ Pendente | — |"
        )
        novas.append(linha_md)

    if not novas:
        return 0

    # Append no final do arquivo
    with TODO.open("a", encoding="utf-8") as f:
        for linha in novas:
            f.write(linha + "\n")
    return len(novas)


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except Exception:
        return 0

    tool_name = payload.get("tool_name", "")
    if tool_name not in ("Edit", "Write", "MultiEdit"):
        return 0

    tool_input = payload.get("tool_input", {})
    file_path = tool_input.get("file_path", "")
    if not file_path:
        return 0

    # Filtrar: só camada apresentacao
    abs_path = Path(file_path).resolve()
    try:
        rel = abs_path.relative_to(ROOT)
    except ValueError:
        return 0  # Fora do projeto

    rel_str = str(rel)
    if not rel_str.startswith("src/apresentacao/"):
        return 0
    if not (rel_str.endswith(".cpp") or rel_str.endswith(".h")):
        return 0

    if not abs_path.exists():
        return 0

    conteudo = abs_path.read_text(encoding="utf-8", errors="ignore")
    violations = detectar_em_arquivo(rel_str, conteudo)
    if not violations:
        return 0

    n_adicionadas = adicionar_ao_todo(violations)

    # Emite system reminder (stdout JSON conforme contrato Claude Code hooks)
    msg = (
        f"⚠ F31 i18n: {len(violations)} string(s) hardcoded sem tr() em "
        f"`{rel_str}` (linhas: "
        f"{', '.join(str(v['linha']) for v in violations[:5])}"
        f"{'…' if len(violations) > 5 else ''}). "
        f"{n_adicionadas} pendência(s) nova(s) registrada(s) na TODO.md "
        f"como PEND-i18n-*. Regra do projeto: nunca deixar string hardcoded — "
        f"envolver em tr() + traduzir nos 6 locales imediatamente. "
        f"Veja memória `feedback_i18n_enforce.md` para fluxo completo."
    )
    response = {
        "hookSpecificOutput": {
            "hookEventName": "PostToolUse",
            "additionalContext": msg,
        }
    }
    print(json.dumps(response))
    return 0


if __name__ == "__main__":
    sys.exit(main())
