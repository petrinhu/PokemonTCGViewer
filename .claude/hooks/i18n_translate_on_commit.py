#!/usr/bin/env python3
"""F31 — Hook PostToolUse em Bash que detecta `git commit` e, se houver
strings unfinished nos .ts, dispara o fluxo de tradução LLM nos 6 locales.

Funcionamento:
1. Lê o input JSON do hook (PostToolUse contract).
2. Se o tool foi Bash e o command começa com `git commit`, prossegue.
3. Roda `cmake --build build_cxx23_strict --target update_translations`
   para garantir que `lupdate` extraiu as strings novas.
4. Lê cada `i18n/ptcgv_<locale>.ts` e conta entradas
   `<translation type="unfinished">` (excluindo `pt_BR` e `de_synthetic`).
5. Se há unfinished, emite system reminder INSTRUINDO o agente principal
   a invocar a skill `i18n_traduzir` que orquestra os 6 agentes paralelos.

Não bloqueia o commit (auto mode prefere ação). Mas força o agente a
fechar o ciclo na mesma sessão antes de seguir para outro trabalho.
"""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LOCALES = ["en", "ja_JP", "de_DE", "fr_FR", "es_419", "es_ES"]


def contar_unfinished(ts_path: Path) -> int:
    if not ts_path.exists():
        return 0
    texto = ts_path.read_text(encoding="utf-8", errors="ignore")
    return len(re.findall(r'<translation\s+type="unfinished"', texto))


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except Exception:
        return 0

    if payload.get("tool_name") != "Bash":
        return 0

    cmd = payload.get("tool_input", {}).get("command", "")
    # Detecta git commit (incluindo formas como `git commit -m ...`,
    # `git commit -am`, `git commit --amend`, etc).
    if not re.search(r'\bgit\s+commit\b', cmd):
        return 0

    # Roda lupdate via target update_translations se o build dir existir.
    build_dir = ROOT / "build_cxx23_strict"
    if build_dir.exists() and shutil.which("cmake"):
        try:
            subprocess.run(
                ["cmake", "--build", str(build_dir),
                 "--target", "update_translations"],
                cwd=str(ROOT), capture_output=True, timeout=60, check=False,
            )
        except Exception:
            pass

    # Conta unfinished por locale.
    pendentes = {}
    for loc in LOCALES:
        ts = ROOT / "i18n" / f"ptcgv_{loc}.ts"
        n = contar_unfinished(ts)
        if n > 0:
            pendentes[loc] = n

    if not pendentes:
        return 0

    total = sum(pendentes.values())
    detalhes = ", ".join(f"{l}={n}" for l, n in pendentes.items())

    msg = (
        f"⚠ F31 i18n auto-translate: {total} string(s) unfinished após "
        f"`git commit` ({detalhes}). REGRA DO PROJETO: nada fica por traduzir "
        f"depois do commit. AÇÃO IMEDIATA OBRIGATÓRIA: invoque a skill "
        f"`i18n_traduzir` (via Skill tool) que orquestra 6 agentes paralelos, "
        f"um por locale, lê i18n/glossario_oficial.md, gera as traduções "
        f"LLM, atualiza os JSONs e roda aplicar_traducao.py para fechar o "
        f"ciclo. Não pule esse passo nem deixe para depois."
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
