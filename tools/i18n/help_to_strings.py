#!/usr/bin/env python3
"""F31 Task 5: gera src/apresentacao/widgets/help_strings_gerado.cpp
a partir de resources/help/conteudo.master.json.

Cada string traduzível (titulo / infantil / adulto) é registrada via
QCoreApplication::translate("help", "<texto pt-br>") numa função no-op
que existe SOMENTE para o lupdate capturar — ela nunca é chamada em
runtime. O lookup real em ModeloAjuda usa o mesmo contexto "help" e
recebe o texto pt-br como source, então o Qt resolve para o locale
corrente automaticamente."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC  = ROOT / "resources" / "help" / "conteudo.master.json"
DST  = ROOT / "src" / "apresentacao" / "widgets" / "help_strings_gerado.cpp"


def escapar(texto: str) -> str:
    """Escape para C++ string literal: barra invertida, aspas, newline."""
    return (texto.replace("\\", "\\\\")
                  .replace('"', '\\"')
                  .replace("\n", "\\n"))


def main() -> int:
    if not SRC.exists():
        print(f"ERRO: {SRC} não existe")
        return 1

    data = json.loads(SRC.read_text(encoding="utf-8"))
    nodes = data.get("nos", [])

    linhas = [
        "// AUTO-GERADO por tools/i18n/help_to_strings.py — NÃO EDITAR.",
        "// Alimenta o lupdate com strings do conteudo.master.json.",
        "// Função nunca é chamada em runtime — existe só para o Qt",
        "// Linguist capturar as fontes pt-br via QCoreApplication::translate.",
        "",
        "#include <QCoreApplication>",
        "",
        "namespace { [[maybe_unused]] void _help_strings_para_lupdate() {",
    ]

    contagem = 0
    for no in nodes:
        for campo in ("titulo", "infantil", "adulto"):
            texto = no.get(campo, "")
            if not texto: continue
            linhas.append(
                f'    QCoreApplication::translate("help", "{escapar(texto)}");')
            contagem += 1

    linhas += ["}}  // namespace", ""]

    DST.write_text("\n".join(linhas), encoding="utf-8")
    print(f"Gerado {DST.relative_to(ROOT)} ({contagem} strings, {len(nodes)} nós)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
