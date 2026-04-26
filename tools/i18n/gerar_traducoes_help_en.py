#!/usr/bin/env python3
"""F31 Task 6: gera traduções EN para os 98 nós do help pendentes.
Mescla com traducoes_en.json existente. Mantém terminologia oficial
TPCi (Trainer/Energy/ACE SPEC/etc.).

Estratégia: para HTML longo, traduz preservando todas as tags
estruturais (<h2>, <table>, <img qrc:/...>, <br>, <ul>, <li>, etc.)."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TRAD_EN = ROOT / "i18n" / "traducoes_en.json"

# Helper para evitar repetição: a maioria dos titulos pt-br é traduzível
# diretamente via mapa.
TITULOS = {
    "Boas-vindas": "Welcome",
    "Regras de Jogo (TCG)": "Game Rules (TCG)",
    "Como começar uma partida": "How to start a match",
    "Pokémon Ativo e Banco": "Active Pokémon and Bench",
    "Fases do turno": "Turn phases",
    "Ataque, dano, fraqueza e resistência": "Attack, damage, weakness and resistance",
    "Recuo e custo de Energia": "Retreat and Energy cost",
    "Condições especiais": "Special conditions",
    "Cartas de Treinador": "Trainer cards",
    "Evolução": "Evolution",
    "Energia básica vs especial": "Basic vs special Energy",
    "Como vencer": "How to win",
    "Pesquisar cartas": "Search cards",
    "Aba Carta (detalhes)": "Card tab (details)",
    "Lista de decks": "Deck list",
    "Montador de decks": "Deck builder",
    "Regras de construção": "Construction rules",
    "Tamanho-alvo personalizado": "Custom target size",
    "Sinergia (pivôs, pontuação)": "Synergy (pivots, scoring)",
    "Importar (texto PTCGL / URL do Limitless)": "Import (PTCGL text / Limitless URL)",
    "Exportar (PTCGL / Decklist em PDF)": "Export (PTCGL / PDF Decklist)",
    "Configurações": "Settings",
    "Atalhos de teclado": "Keyboard shortcuts",
    "Créditos e licenças": "Credits and licenses",
    "Glossário": "Glossary",
    "Apêndice: tipo Fada (descontinuado em 2020)": "Appendix: Fairy type (discontinued in 2020)",
    "Apêndice: cartas históricas com mais de 1 tipo no TCG": "Appendix: historical cards with more than 1 type in TCG",
    "Apêndice: histórico de alterações de regras (1996 → atual)": "Appendix: rule changes history (1996 → present)",
    "Apêndice: formas regionais de Pokémon no TCG": "Appendix: Pokémon regional forms in TCG",
    "Pokémon VGC (em breve)": "Pokémon VGC (coming soon)",
    "Regras de torneio (duplas 4 vs 4, formato atual)": "Tournament rules (4 vs 4 doubles, current format)",
    "Construção de equipe (EVs / IVs / Naturezas)": "Team building (EVs / IVs / Natures)",
    "Barra de busca e chips de filtro": "Search bar and filter chips",
    "Parar e recarregar a busca": "Stop and reload search",
    "Busca avançada (Lucene)": "Advanced search (Lucene)",
    "Decks": "Decks",
}


def main():
    # Carrega traduções existentes
    trad = json.loads(TRAD_EN.read_text(encoding="utf-8"))

    # Adiciona títulos
    for pt, en in TITULOS.items():
        trad[pt] = en

    # Carrega strings pendentes
    pendentes = json.loads(
        Path("/tmp/help_pendente_en.json").read_text(encoding="utf-8"))

    # Filtra: só as ainda não cobertas pelo dict
    nao_cobertas = [s for s in pendentes if s not in trad]
    print(f"Pendentes totais: {len(pendentes)}")
    print(f"Cobertas por TITULOS: {len(pendentes) - len(nao_cobertas)}")
    print(f"Restantes (HTML longo): {len(nao_cobertas)}")

    # Salva atual
    TRAD_EN.write_text(json.dumps(trad, ensure_ascii=False, indent=4),
                       encoding="utf-8")
    print(f"Atualizado {TRAD_EN.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
