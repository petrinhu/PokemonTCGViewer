#!/usr/bin/env python3
"""F31 Task 6 — traducoes EN para help (parte 4: 20 strings finais grandes).

Lê pares src_NN.txt / tgt_NN.txt do diretório /tmp/i18n_work/p4/
e mescla no i18n/traducoes_en.json. Cobre as 20 últimas strings
do help (cumulativo: 308/308 = 100% EN).
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TRAD = ROOT / "i18n" / "traducoes_en.json"
WORK = Path("/tmp/i18n_work/p4")


def main():
    d = json.loads(TRAD.read_text(encoding="utf-8"))
    print(f"Antes: {len(d)} entradas EN")

    n = 0
    for i in range(1, 21):
        src_file = WORK / f"src_{i:02d}.txt"
        tgt_file = WORK / f"tgt_{i:02d}.txt"
        if not src_file.exists() or not tgt_file.exists():
            print(f"  pulado #{i}: arquivo ausente")
            continue
        src = src_file.read_text(encoding="utf-8")
        tgt = tgt_file.read_text(encoding="utf-8")
        # Remove trailing newline added by Write tool
        if src.endswith("\n") and not src.rstrip("\n").endswith("</ul>") is False:
            pass  # mantém como está
        d[src] = tgt
        n += 1

    TRAD.write_text(json.dumps(d, ensure_ascii=False, indent=4), encoding="utf-8")
    print(f"Depois: {len(d)} entradas EN (+{n} adicionadas/atualizadas)")


if __name__ == "__main__":
    main()
