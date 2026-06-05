#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gate de cobertura de tradução por DIVERGÊNCIA-DA-SOURCE.

PROBLEMA QUE RESOLVE
--------------------
O gate ingênuo mede apenas a ausência de ``type="unfinished"`` nos ``.ts``.
Isso dá falso-verde: quando uma mensagem é copiada do inglês como fallback
(``copiar_en_para_outros.py``), o Qt Linguist a marca como "finished" mesmo
sem tradução real. O locale aparece 100% "completo" enquanto está exibindo
texto em inglês.

ESTE GATE mede cobertura REAL: para cada locale não-en, calcula a fração de
mensagens cuja ``<translation>`` DIFERE da ``<translation>`` correspondente em
``ptcgv_en.ts``. Igual ao EN == fallback == NÃO traduzido para aquele locale.

CASAGEM
-------
A chave de uma mensagem é a tripla (contexto, source, comment), porque a mesma
``<source>`` pode aparecer em contextos distintos (ex.: "Exportar" em AbaDecks
e AbaDeckbuilder) com traduções potencialmente diferentes.

LIMIAR
------
Exit code != 0 se algum locale ficar abaixo de ``--min`` (padrão 95%).

USO
---
    python3 tools/i18n/cobertura_i18n.py
    python3 tools/i18n/cobertura_i18n.py --min 90 --listar-fallback help
    python3 tools/i18n/cobertura_i18n.py --i18n-dir i18n --en ptcgv_en.ts
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

# defusedxml endurece o parser contra XXE e billion-laughs. Os .ts são gerados
# localmente pelo lupdate, mas usar o parser seguro é gratuito e correto.
# Fallback para a stdlib caso defusedxml não esteja instalado no ambiente de CI.
try:
    import defusedxml.ElementTree as ET  # type: ignore
except ImportError:  # pragma: no cover
    import xml.etree.ElementTree as ET  # noqa: S405
    print(
        "AVISO: defusedxml não instalado; usando xml.etree (instale com "
        "'pip install defusedxml' para parsing endurecido).",
        file=sys.stderr,
    )

# Locales não-en avaliados contra o en.ts. Source canônica = pt-br (fora daqui).
LOCALES_NAO_EN = ["de_DE", "es_419", "es_ES", "fr_FR", "ja_JP"]
LIMIAR_PADRAO = 95.0


def _texto(el):
    """Texto de um elemento, ou string vazia. Preserva exatamente o conteúdo."""
    if el is None:
        return ""
    return el.text or ""


def carregar_mensagens(caminho: Path) -> dict[tuple[str, str, str], str]:
    """Mapeia (contexto, source, comment) -> texto da translation.

    Mensagens marcadas como ``type="unfinished"`` ou ``type="vanished"`` são
    incluídas com sua translation atual (string vazia se não houver), porque
    para fins de cobertura real o que importa é o TEXTO, não o flag do Qt.
    """
    arvore = ET.parse(caminho)
    raiz = arvore.getroot()
    mensagens: dict[tuple[str, str, str], str] = {}
    for ctx in raiz.findall("context"):
        nome_ctx = _texto(ctx.find("name"))
        for msg in ctx.findall("message"):
            source = _texto(msg.find("source"))
            comment = _texto(msg.find("comment"))
            chave = (nome_ctx, source, comment)
            mensagens[chave] = _texto(msg.find("translation"))
    return mensagens


def avaliar_locale(
    msgs_en: dict[tuple[str, str, str], str],
    msgs_loc: dict[tuple[str, str, str], str],
):
    """Retorna (total, universais, traduziveis, divergentes, fallbacks, ausentes).

    - total: nº de chaves do en.ts (universo de mensagens).
    - universais: chaves cuja SOURCE (pt-br) já é idêntica à translation EN —
      tokens não-traduzíveis (placeholders %1, números, mecânicas ACE SPEC/EX,
      nomes próprios). Não há o que "divergir"; ficam FORA do denominador.
    - traduziveis: total - universais (denominador real de cobertura).
    - divergentes: traduzíveis cuja translation no locale != translation do en.ts
      (e não vazia) => traduzida de verdade.
    - fallbacks: traduzíveis cuja translation é IDÊNTICA ao en (fallback real).
    - ausentes: chaves do en.ts sem entrada no locale (sub-traduzido).
    """
    total = len(msgs_en)
    universais = 0
    divergentes = 0
    fallbacks: list[tuple[str, str, str]] = []
    ausentes: list[tuple[str, str, str]] = []
    for chave, trad_en in msgs_en.items():
        source = chave[1]
        # Token universal: a source pt-br já é idêntica ao EN -> idêntico em
        # qualquer locale é o esperado, não um gap. Não conta no denominador.
        if source == trad_en:
            universais += 1
            continue
        if chave not in msgs_loc:
            ausentes.append(chave)
            continue
        trad_loc = msgs_loc[chave]
        if trad_loc and trad_loc != trad_en:
            divergentes += 1
        else:
            # idêntica ao EN (fallback) ou vazia => não traduzida de verdade
            fallbacks.append(chave)
    traduziveis = total - universais
    return total, universais, traduziveis, divergentes, fallbacks, ausentes


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Gate de cobertura i18n por divergência-da-source (vs en.ts)."
    )
    parser.add_argument("--i18n-dir", default="i18n", help="Diretório dos .ts")
    parser.add_argument("--en", default="ptcgv_en.ts", help="Arquivo do locale en (referência)")
    parser.add_argument(
        "--min", type=float, default=LIMIAR_PADRAO,
        help="Cobertura mínima exigida por locale (%%). Padrão 95.",
    )
    parser.add_argument(
        "--listar-fallback", default=None,
        help="Imprime as sources que são fallback EN. Valor: nome de contexto "
             "(ex.: 'help') para filtrar, ou 'todos' para todos os contextos.",
    )
    args = parser.parse_args()

    base = Path(args.i18n_dir)
    en_path = base / args.en
    if not en_path.exists():
        print(f"ERRO: en.ts não encontrado em {en_path}", file=sys.stderr)
        return 2

    msgs_en = carregar_mensagens(en_path)

    print(f"Referência (universo): {en_path}  —  {len(msgs_en)} mensagens\n")
    print("(tokens universais — source pt-br == EN, ex.: %1, números, ACE SPEC — "
          "ficam fora do denominador)\n")
    cabecalho = f"{'locale':<10} {'traduzív':>8} {'divergentes':>12} {'cobertura':>10} {'fallback':>9} {'ausentes':>9}"
    print(cabecalho)
    print("-" * len(cabecalho))

    falhou = False
    fallbacks_por_locale: dict[str, list[tuple[str, str, str]]] = {}
    for loc in LOCALES_NAO_EN:
        loc_path = base / f"ptcgv_{loc}.ts"
        if not loc_path.exists():
            print(f"{loc:<10} {'AUSENTE - arquivo .ts não encontrado'}")
            falhou = True
            continue
        msgs_loc = carregar_mensagens(loc_path)
        total, universais, traduziveis, divergentes, fallbacks, ausentes = avaliar_locale(msgs_en, msgs_loc)
        cobertura = (divergentes / traduziveis * 100.0) if traduziveis else 0.0
        marca = "" if cobertura >= args.min else "  <- ABAIXO DO LIMIAR"
        print(
            f"{loc:<10} {traduziveis:>8} {divergentes:>12} {cobertura:>9.1f}% "
            f"{len(fallbacks):>9} {len(ausentes):>9}{marca}"
        )
        fallbacks_por_locale[loc] = fallbacks
        if cobertura < args.min:
            falhou = True

    print()
    print(f"Limiar exigido: {args.min:.1f}% de divergência-da-source por locale.")

    if args.listar_fallback:
        filtro = args.listar_fallback
        print(f"\n=== Sources em FALLBACK EN (filtro de contexto: '{filtro}') ===")
        # União das chaves que são fallback em PELO MENOS um locale, dedup por source.
        vistos: set[str] = set()
        linhas: list[str] = []
        for loc in LOCALES_NAO_EN:
            for (ctx, source, comment) in fallbacks_por_locale.get(loc, []):
                if filtro != "todos" and ctx != filtro:
                    continue
                if source in vistos:
                    continue
                vistos.add(source)
                linhas.append(source)
        for s in linhas:
            print(s)
        print(f"\nTotal de sources distintas em fallback (contexto '{filtro}'): {len(linhas)}")

    return 1 if falhou else 0


if __name__ == "__main__":
    raise SystemExit(main())
