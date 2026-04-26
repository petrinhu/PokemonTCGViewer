#!/usr/bin/env python3
"""F31 enforce hook — PostToolUse em Edit/Write/MultiEdit em
src/apresentacao/**/*.{cpp,h}.

Comportamento:
- Detecta strings hardcoded em padrões conhecidos sem `tr()`.
- AUTO-WRAP em padrões claros (alta confiança): reescreve
  `setText("...")` -> `setText(tr("..."))` etc. quando a string não
  está na BLACKLIST e não tem caracteres ambíguos.
- WARNING (não-mutativo) para padrões ambíguos: helper com arg
  variável, concatenação de strings, ternário, ou string que parece
  identificador técnico (snake_case / sem espaço). Loga pendência
  na TODO.md.
- O `i18n_translate_on_commit.py` complementa fechando o ciclo de
  tradução nos 6 locales no momento do commit.

Lê input JSON via stdin (PostToolUse hook contract):
    { "tool_name": str, "tool_input": {...}, "tool_response": {...} }

Exit codes:
    0 = sem warning (ou warning emitido / auto-wrap aplicado)
    Não há código de bloqueio (auto mode prefere ação)."""
import json
import os
import re
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TODO = ROOT / "TODO.md"

# Padrões de ALTA CONFIANÇA: nome de função canônico, primeiro arg
# literal, escopo claro de que a string vai para o usuário. Sujeitos
# a auto-wrap automático.
PADROES_ALTA_CONFIANCA = [
    re.compile(r'(\bsetText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetPlaceholderText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetToolTip\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetWindowTitle\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\baddAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bnew QPushButton\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QLabel\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
]

# Padrões de MÉDIA CONFIANÇA: helpers locais cujo nome sugere construção
# de widget. Só warning + pendência (não auto-wrap, pois o helper pode
# fazer coisa diferente).
PADROES_MEDIA_CONFIANCA = [
    re.compile(
        r'(\b(?:criar|adicionar|add|make)\w*\(\s*)'
        r'"([^"\\]*(?:\\.[^"\\]*)*)"'
    ),
]

# União usada para detecção + decisão de wrap.
PADROES = PADROES_ALTA_CONFIANCA + PADROES_MEDIA_CONFIANCA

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
    """Retorna lista de violations: {arquivo, linha, texto, snippet,
    confianca}. confianca ∈ {"alta", "media"}."""
    violations = []
    for n_linha, linha in enumerate(conteudo.split("\n"), 1):
        # Pula linhas de comentário óbvias
        if linha.lstrip().startswith("//"):
            continue
        for pat in PADROES:
            confianca = "alta" if pat in PADROES_ALTA_CONFIANCA else "media"
            for m in pat.finditer(linha):
                texto = m.group(2)
                if not vale_a_pena(texto):
                    continue
                # Pula se já dentro de tr( visivelmente
                start = m.start()
                contexto_antes = linha[max(0, start - 20):start]
                if "tr(" in contexto_antes:
                    continue
                violations.append({
                    "arquivo": rel_path,
                    "linha": n_linha,
                    "texto": texto,
                    "snippet": linha.strip()[:120],
                    "confianca": confianca,
                })
    return violations


def auto_wrap_em_arquivo(abs_path: Path) -> int:
    """Para padrões de ALTA confiança em strings que valem a pena, edita
    o arquivo in-place envolvendo em tr(). Retorna número de wraps
    aplicados. Ignora se a linha for comentário ou já tiver tr() antes."""
    conteudo = abs_path.read_text(encoding="utf-8", errors="ignore")
    linhas = conteudo.split("\n")
    aplicados = 0

    for i, linha in enumerate(linhas):
        if linha.lstrip().startswith("//"):
            continue
        nova = linha
        for pat in PADROES_ALTA_CONFIANCA:
            # Substitui da direita para a esquerda para não invalidar offsets.
            for m in reversed(list(pat.finditer(nova))):
                texto = m.group(2)
                if not vale_a_pena(texto):
                    continue
                start = m.start()
                contexto_antes = nova[max(0, start - 20):start]
                if "tr(" in contexto_antes:
                    continue
                # `m.group(1)` = prefixo (ex: 'setText( '), `m.group(2)` =
                # conteúdo string. Reescreve para `prefixo tr("...")`.
                # Preserva o trecho final pós-string (ex: ', this)' em
                # `new QPushButton("X", this)`).
                pre   = m.group(1)
                str_l = m.group(0)[len(pre): m.end() - m.start()]
                # Mas mais simples e seguro: usa o índice exato.
                inicio_str = m.start() + len(pre)
                fim_str    = inicio_str + 1 + len(texto) + 1  # "..."
                literal_full = nova[inicio_str:fim_str]  # inclui aspas
                wrapped = f'tr({literal_full})'
                nova = nova[:inicio_str] + wrapped + nova[fim_str:]
                aplicados += 1
        linhas[i] = nova

    if aplicados > 0:
        abs_path.write_text("\n".join(linhas), encoding="utf-8")
    return aplicados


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

    # Auto-wrap: padrões de alta confiança são reescritos in-place.
    n_wrap = auto_wrap_em_arquivo(abs_path)

    # Re-detecta após o wrap — alta confiança já foi resolvido.
    if n_wrap > 0:
        conteudo = abs_path.read_text(encoding="utf-8", errors="ignore")
        violations = detectar_em_arquivo(rel_str, conteudo)

    n_adicionadas = adicionar_ao_todo(violations)

    if n_wrap == 0 and not violations:
        return 0

    # Emite system reminder (stdout JSON conforme contrato Claude Code hooks)
    partes = []
    if n_wrap > 0:
        partes.append(
            f"✏ Auto-wrap aplicado em {n_wrap} string(s) de alta confiança."
        )
    if violations:
        partes.append(
            f"⚠ {len(violations)} string(s) restantes (média/baixa confiança) "
            f"em `{rel_str}` linhas "
            f"{', '.join(str(v['linha']) for v in violations[:5])}"
            f"{'…' if len(violations) > 5 else ''}. "
            f"{n_adicionadas} pendência(s) nova(s) na TODO.md como PEND-i18n-*. "
            f"REVISÃO MANUAL: o helper pode não ser user-facing — verifique "
            f"caso a caso se vale `tr()`."
        )
    if n_wrap > 0:
        partes.append(
            "Próximo passo automático: tradução LLM nos 6 locales será "
            "disparada no `git commit` via hook i18n_translate_on_commit."
        )
    msg = " ".join(partes)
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
