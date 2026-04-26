#!/usr/bin/env python3
"""F31 Task 6 follow-up: aplica tr() em strings hardcoded visíveis em
widgets de apresentacao/. Padrões cobertos:
    setText("X")          → setText(tr("X"))
    setPlaceholderText("X") → setPlaceholderText(tr("X"))
    setToolTip("X")       → setToolTip(tr("X"))
    setWindowTitle("X")   → setWindowTitle(tr("X"))
    addAction("X")        → addAction(tr("X"))
    new QPushButton("X"   → new QPushButton(tr("X")
    new QLabel("X"        → new QLabel(tr("X")

Pula:
    - strings já dentro de tr() ou QStringLiteral
    - URLs/paths
    - símbolos sozinhos (1-2 chars)
    - comentários (linha começando com //)"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Padrão: chamada de método com 1ª arg = string literal "..."
# Captura: prefixo (até o "), conteúdo da string, sufixo (a partir de ")
PADROES = [
    re.compile(r'(\bsetText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetPlaceholderText\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetToolTip\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bsetWindowTitle\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\baddAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"(\s*\))'),
    re.compile(r'(\bnew QPushButton\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QLabel\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
    re.compile(r'(\bnew QAction\(\s*)"([^"\\]*(?:\\.[^"\\]*)*)"'),
]

# Strings que NÃO devem virar tr() — símbolos, paths, etc.
BLACKLIST = {
    "", "  ", "...", "…", "—", "▶", "⟳", "−", "🔍", "×",
    "%1", "%2", "%n", "  %1  ", "OK",
}


def vale_a_pena(texto: str) -> bool:
    """True se a string deve virar tr()."""
    s = texto.strip()
    if not s: return False
    if s in BLACKLIST: return False
    if len(s) < 2: return False
    # Paths, URLs, IDs
    if s.startswith("qrc:/") or s.startswith("http") or s.startswith(":/"):
        return False
    if s.startswith("/") or s.startswith("./"):
        return False
    # CSS/QSS
    if any(s.startswith(p) for p in ("color:", "background:", "font-", "padding:")):
        return False
    # Atalhos puros
    if re.fullmatch(r'(Ctrl|Alt|Shift|Meta)(\+\w+)*', s):
        return False
    # Object names internos (não traduzir): contém só ASCII letras/dígitos/_
    if re.fullmatch(r'[a-zA-Z][a-zA-Z0-9_]*', s) and len(s) < 12:
        # Heurística: pode ser objectName interno tipo "primary", "danger"
        # Mas pode ser também label tipo "Buscar". Deixar passar — se
        # não for visível, apenas não causa problema (string traduzível extra).
        pass
    return True


def aplicar(linha: str) -> tuple[str, int]:
    """Aplica todos os padrões. Retorna (linha modificada, n substituições)."""
    n = 0
    nova = linha
    if "//" in linha:
        # Pula linha de comentário (heurística simples)
        idx = linha.find("//")
        codigo = linha[:idx]
        comentario = linha[idx:]
    else:
        codigo = linha
        comentario = ""

    for pat in PADROES:
        def sub(m):
            nonlocal n
            prefix = m.group(1)
            texto = m.group(2)
            sufixo = m.group(3) if m.lastindex >= 3 else ""
            if not vale_a_pena(texto):
                return m.group(0)
            # Já está dentro de tr()? Verificar prefixo no contexto maior
            # (heurística: se "tr(" aparece imediatamente antes do prefix, pula)
            n += 1
            return f'{prefix}tr("{texto}"){sufixo}'
        codigo = pat.sub(sub, codigo)

    return codigo + comentario, n


def main():
    arquivos = list((ROOT / "src/apresentacao/widgets").glob("*.cpp")) + \
               list((ROOT / "src/apresentacao/dialogos").glob("*.cpp"))

    total = 0
    for arq in arquivos:
        conteudo = arq.read_text(encoding="utf-8")
        linhas = conteudo.split("\n")
        novas = []
        n_arq = 0
        for linha in linhas:
            nova, n = aplicar(linha)
            novas.append(nova)
            n_arq += n
        if n_arq > 0:
            arq.write_text("\n".join(novas), encoding="utf-8")
            print(f"  {arq.relative_to(ROOT)}: {n_arq} subs")
            total += n_arq

    print(f"\nTotal: {total} substituições")


if __name__ == "__main__":
    main()
