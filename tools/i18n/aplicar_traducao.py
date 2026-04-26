#!/usr/bin/env python3
"""F31 Task 6: aplica traduções de i18n/traducoes_<locale>.json no
arquivo i18n/ptcgv_<locale>.ts. Preserva entries não traduzidas como
"unfinished" (Qt fallback automático para pt_BR via QTranslator).

Uso:
    python3 tools/i18n/aplicar_traducao.py <locale>

Onde <locale> é um de: en, ja_JP, de_DE, fr_FR, es_419, es_ES.

Adiciona metadados no header do .ts:
    <extra-translation-source>llm:claude-opus-4-7</extra>
    <extra-human-reviewed>false</extra>
"""
import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LOCALES_VALIDOS = {"en", "ja_JP", "de_DE", "fr_FR", "es_419", "es_ES"}


def main(locale: str) -> int:
    if locale not in LOCALES_VALIDOS:
        print(f"ERRO: locale '{locale}' inválido. Use: {sorted(LOCALES_VALIDOS)}")
        return 1

    trad_path = ROOT / "i18n" / f"traducoes_{locale}.json"
    ts_path   = ROOT / "i18n" / f"ptcgv_{locale}.ts"

    if not trad_path.exists():
        print(f"ERRO: {trad_path} não existe — crie o arquivo de traduções primeiro")
        return 1

    traducoes = json.loads(trad_path.read_text(encoding="utf-8"))
    print(f"Traduções carregadas: {len(traducoes)} entradas")

    tree = ET.parse(ts_path)
    root = tree.getroot()

    aplicadas = 0
    nao_encontradas = 0
    pendentes = 0

    for ctx in root.iter("context"):
        for msg in ctx.findall("message"):
            src = msg.find("source")
            trans = msg.find("translation")
            if src is None or src.text is None: continue
            chave = src.text
            if chave in traducoes:
                trans.text = traducoes[chave]
                # Remover marcação "unfinished"
                trans.attrib.pop("type", None)
                aplicadas += 1
            else:
                pendentes += 1

    # Marcar metadados no header (idempotente)
    metadados = {
        "extra-translation-source": "llm:claude-opus-4-7",
        "extra-human-reviewed": "false",
    }
    for tag, valor in metadados.items():
        existente = root.find(tag)
        if existente is None:
            elem = ET.Element(tag)
            elem.text = valor
            root.insert(0, elem)
        else:
            existente.text = valor

    tree.write(ts_path, encoding="utf-8", xml_declaration=True)
    print(f"OK — locale={locale}")
    print(f"  Aplicadas: {aplicadas}")
    print(f"  Pendentes (não traduzidas): {pendentes}")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(1)
    sys.exit(main(sys.argv[1]))
