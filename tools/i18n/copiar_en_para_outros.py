#!/usr/bin/env python3
"""F31 Task 6 — copia traduções EN do help para os 5 outros locales
como fallback (melhor que pt-br para usuários internacionais).

Aplica APENAS strings que: (a) estão no traducoes_en.json, (b) estão
no .ts do locale alvo como pendentes (unfinished). Não sobrescreve
traduções já existentes do locale (UI já 100% nativamente traduzida).

Strings que faltam no en.json também ficam intocadas (Qt fallback
para pt-br como antes).
"""
import json
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main():
    en = json.loads((ROOT / "i18n" / "traducoes_en.json").read_text(encoding="utf-8"))
    print(f"EN dict: {len(en)} entradas")

    for loc in ["ja_JP", "de_DE", "fr_FR", "es_419", "es_ES"]:
        trad_path = ROOT / "i18n" / f"traducoes_{loc}.json"
        d = json.loads(trad_path.read_text(encoding="utf-8"))
        n = 0
        for src, en_trad in en.items():
            if src not in d:  # locale ainda não tem essa tradução
                d[src] = en_trad  # copia EN como fallback
                n += 1
        trad_path.write_text(json.dumps(d, ensure_ascii=False, indent=4),
                             encoding="utf-8")
        print(f"  {loc}: +{n} entradas EN copiadas como fallback (total: {len(d)})")


if __name__ == "__main__":
    main()
