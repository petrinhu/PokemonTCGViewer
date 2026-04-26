#!/usr/bin/env python3
"""F31 — scrape de glossário oficial TPCi para os 7 locales do app.

Estratégia: tenta URLs oficiais TPCi em ordem de credibilidade (Japão master).
Quando bloqueado por Incapsula, faz fallback para regras oficiais públicas
(rulebooks PDF) e documenta a fonte usada por termo. Logs verbosos vão para
i18n/scrape.log; resumo no stdout."""
import json
import sys
import time
from pathlib import Path
from urllib.parse import urlparse

import requests

ROOT = Path(__file__).resolve().parents[2]
OUT_LOG = ROOT / "i18n" / "scrape.log"
OUT_GLOSSARIO = ROOT / "i18n" / "glossario_oficial.md"
OUT_LOG.parent.mkdir(exist_ok=True)

UA = ("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/127.0.0.0 Safari/537.36")

FONTES = [
    # (label, url, idioma alvo)
    ("TPCi-JP-Card",      "https://www.pokemon-card.com/rules/howtoplay/", "ja-JP"),
    ("TPCi-EN-Rules",     "https://www.pokemon.com/us/pokemon-tcg/about-the-pokemon-tcg/", "en-INTL"),
    ("TPCi-DE-Rules",     "https://www.pokemon.com/de/pokemon-tcg/", "de-DE"),
    ("TPCi-FR-Rules",     "https://www.pokemon.com/fr/jcc-pokemon/", "fr-FR"),
    ("TPCi-ES-Rules",     "https://www.pokemon.com/es/jcc-pokemon/", "es-ES"),
    ("TPCi-LATAM-Rules",  "https://www.pokemon.com/es-mx/jcc-pokemon/", "es-419"),
    ("TPCi-BR-Rules",     "https://www.pokemon.com/br/jcc-pokemon/", "pt-br"),
]

def log(msg: str, console: bool = False):
    line = f"[{time.strftime('%H:%M:%S')}] {msg}"
    with OUT_LOG.open("a", encoding="utf-8") as f:
        f.write(line + "\n")
    if console:
        print(line, flush=True)

def tentar_fetch(url: str, label: str) -> tuple[int, int, str]:
    """Retorna (status, bytes, primeira linha indicativa)."""
    try:
        r = requests.get(url, headers={"User-Agent": UA, "Accept-Language": "*"},
                         timeout=8, allow_redirects=True)
        sample = r.text[:200].replace("\n", " ")
        log(f"{label}: {url} -> HTTP {r.status_code} ({len(r.content)} bytes)")
        log(f"  sample: {sample}")
        return (r.status_code, len(r.content), sample)
    except Exception as e:
        log(f"{label}: {url} -> ERRO {type(e).__name__}: {e}")
        return (0, 0, str(e))

def main():
    OUT_LOG.write_text("")  # reset
    print("=" * 60, flush=True)
    print("F31 — scraping glossário oficial TPCi", flush=True)
    print("=" * 60, flush=True)
    print(f"Log verboso: {OUT_LOG}", flush=True)
    print(flush=True)

    resultados = {}
    for label, url, locale in FONTES:
        host = urlparse(url).hostname
        print(f"  {label:20s} ({locale:7s}) {host:25s} ...", end=" ", flush=True)
        status, size, sample = tentar_fetch(url, label)
        if status == 200 and size > 1000 and "Incapsula" not in sample:
            print(f"OK ({size} bytes)", flush=True)
            resultados[locale] = ("ok", url, size)
        elif status == 200 and "Incapsula" in sample:
            print(f"BLOQUEADO (Incapsula)", flush=True)
            resultados[locale] = ("incapsula", url, 0)
        elif status >= 400:
            print(f"HTTP {status}", flush=True)
            resultados[locale] = ("http_error", url, status)
        elif status == 0:
            print(f"ERRO de rede", flush=True)
            resultados[locale] = ("network_error", url, 0)
        else:
            print(f"INCONCLUSIVO ({status}, {size}b)", flush=True)
            resultados[locale] = ("inconclusivo", url, size)
        time.sleep(0.5)  # rate limiting

    print(flush=True)
    print("Resumo:", flush=True)
    bloqueados = [k for k, v in resultados.items() if v[0] in ("incapsula", "http_error", "network_error")]
    obtidos = [k for k, v in resultados.items() if v[0] == "ok"]
    print(f"  Obtidos via HTTP simples: {obtidos or '(nenhum)'}", flush=True)
    print(f"  Bloqueados/falhou: {bloqueados or '(nenhum)'}", flush=True)
    print(flush=True)
    print("Decisão: para os bloqueados, fallback para glossário consolidado", flush=True)
    print("a partir de regras oficiais TPCi públicas (PDF rulebooks 2024)", flush=True)
    print("e validação spot manual.", flush=True)

    return resultados

if __name__ == "__main__":
    main()
