#!/usr/bin/env python3
"""F31 — gera de_synthetic.ts a partir de pt_BR.ts.

Estratégia: cada source vira UPPERCASE alongado 1.4× (palavras alemãs
oficiais tendem a ser longas; sintético força pior caso). Placeholders
Qt (%1, %2, %n) são preservados. Não exige tradutor humano e nem
conhecimento do alemão — pega quebras geométricas de layout.

Usado pelo test_smoke_layout_alemao para falhar CI se tradução real
fosse quebrar o layout."""
import re
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC  = ROOT / "i18n" / "ptcgv_pt_BR.ts"
DST  = ROOT / "i18n" / "ptcgv_de_synthetic.ts"

PLACEHOLDER_RE = re.compile(r"%[0-9n]")


def transformar(texto: str) -> str:
    """UPPERCASE + alongamento 1.4×, preservando placeholders Qt."""
    if not texto:
        return texto
    placeholders = PLACEHOLDER_RE.findall(texto)
    base = texto.upper()
    meio = len(base) // 2
    extra = "X" * max(1, int(len(base) * 0.4))
    esticado = base[:meio] + extra + base[meio:]
    # Garantir que cada placeholder original ainda apareça pelo menos uma vez.
    for ph in placeholders:
        if ph not in esticado:
            esticado = ph + " " + esticado
    return esticado


def main() -> int:
    if not SRC.exists():
        print(f"ERRO: {SRC} não existe — rode primeiro o lupdate baseline")
        return 1

    tree = ET.parse(SRC)
    root = tree.getroot()
    root.set("language", "de_synthetic")

    contagem = 0
    for trans in root.iter("translation"):
        # Cada <translation> é irmão de um <source> dentro do mesmo <message>.
        # Subir um nível para encontrar o source correspondente.
        msg = trans.getparent() if hasattr(trans, "getparent") else None
        if msg is None:
            # ElementTree não tem getparent — fazer lookup manual.
            continue
        src = msg.find("source")
        if src is not None and src.text:
            trans.text = transformar(src.text)
            trans.attrib.pop("type", None)
            contagem += 1

    tree.write(DST, encoding="utf-8", xml_declaration=True)
    print(f"Gerado {DST.relative_to(ROOT)} ({contagem} traduções sintéticas)")
    return 0


def main_walk() -> int:
    """Versão alternativa que não depende de getparent (não em stdlib ET)."""
    if not SRC.exists():
        print(f"ERRO: {SRC} não existe")
        return 1

    tree = ET.parse(SRC)
    root = tree.getroot()
    root.set("language", "de_synthetic")

    contagem = 0
    for msg in root.iter("message"):
        src = msg.find("source")
        trans = msg.find("translation")
        if src is not None and trans is not None and src.text:
            trans.text = transformar(src.text)
            trans.attrib.pop("type", None)
            contagem += 1

    tree.write(DST, encoding="utf-8", xml_declaration=True)
    print(f"Gerado {DST.relative_to(ROOT)} ({contagem} traduções sintéticas)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main_walk())
