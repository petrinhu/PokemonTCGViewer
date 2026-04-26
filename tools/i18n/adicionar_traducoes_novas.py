#!/usr/bin/env python3
"""F31 Task 6 follow-up: adiciona traduções para as ~36 strings novas
introduzidas pelo aplicar_tr_automatico.py. Mescla nos 6 JSONs."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# {source_pt_br: {locale: tradução}}
NOVAS = {
    "Carregando dados da carta...": {
        "en": "Loading card data...",
        "ja_JP": "カードデータを読み込み中…",
        "de_DE": "Lade Kartendaten...",
        "fr_FR": "Chargement des données de la carte…",
        "es_419": "Cargando datos de la carta…",
        "es_ES": "Cargando datos de la carta…",
    },
    "+ Adicionar a deck": {
        "en": "+ Add to deck",
        "ja_JP": "+ デッキに追加",
        "de_DE": "+ Zum Deck hinzufügen",
        "fr_FR": "+ Ajouter au deck",
        "es_419": "+ Agregar al mazo",
        "es_ES": "+ Añadir al mazo",
    },
    "Jogador": {
        "en": "Player",
        "ja_JP": "プレイヤー",
        "de_DE": "Spieler",
        "fr_FR": "Joueur",
        "es_419": "Jugador",
        "es_ES": "Jugador",
    },
    "Exportar": {
        "en": "Export",
        "ja_JP": "エクスポート",
        "de_DE": "Exportieren",
        "fr_FR": "Exporter",
        "es_419": "Exportar",
        "es_ES": "Exportar",
    },
    "Copiar PTCGL": {
        "en": "Copy PTCGL",
        "ja_JP": "PTCGLをコピー",
        "de_DE": "PTCGL kopieren",
        "fr_FR": "Copier PTCGL",
        "es_419": "Copiar PTCGL",
        "es_ES": "Copiar PTCGL",
    },
    "Salvar PDF…": {
        "en": "Save PDF…",
        "ja_JP": "PDFを保存…",
        "de_DE": "PDF speichern…",
        "fr_FR": "Enregistrer le PDF…",
        "es_419": "Guardar PDF…",
        "es_ES": "Guardar PDF…",
    },
    "Deletar deck": {
        "en": "Delete deck",
        "ja_JP": "デッキを削除",
        "de_DE": "Deck löschen",
        "fr_FR": "Supprimer le deck",
        "es_419": "Eliminar mazo",
        "es_ES": "Eliminar mazo",
    },
    "Tamanho-alvo do deck (padrão oficial: 60)": {
        "en": "Deck target size (official default: 60)",
        "ja_JP": "デッキの目標サイズ(公式デフォルト:60)",
        "de_DE": "Ziel-Deckgröße (offizieller Standard: 60)",
        "fr_FR": "Taille cible du deck (par défaut officiel : 60)",
        "es_419": "Tamaño objetivo del mazo (estándar oficial: 60)",
        "es_ES": "Tamaño objetivo del mazo (estándar oficial: 60)",
    },
    "Sinergia ▶": {
        "en": "Synergy ▶",
        "ja_JP": "シナジー ▶",
        "de_DE": "Synergie ▶",
        "fr_FR": "Synergie ▶",
        "es_419": "Sinergia ▶",
        "es_ES": "Sinergia ▶",
    },
    "+ Novo deck": {
        "en": "+ New deck",
        "ja_JP": "+ 新しいデッキ",
        "de_DE": "+ Neues Deck",
        "fr_FR": "+ Nouveau deck",
        "es_419": "+ Nuevo mazo",
        "es_ES": "+ Nuevo mazo",
    },
    "Importar texto": {
        "en": "Import text",
        "ja_JP": "テキストをインポート",
        "de_DE": "Text importieren",
        "fr_FR": "Importer du texte",
        "es_419": "Importar texto",
        "es_ES": "Importar texto",
    },
    "Deletar": {
        "en": "Delete",
        "ja_JP": "削除",
        "de_DE": "Löschen",
        "fr_FR": "Supprimer",
        "es_419": "Eliminar",
        "es_ES": "Eliminar",
    },
    "Duplicar": {
        "en": "Duplicate",
        "ja_JP": "複製",
        "de_DE": "Duplizieren",
        "fr_FR": "Dupliquer",
        "es_419": "Duplicar",
        "es_ES": "Duplicar",
    },
    "Pesquisar carta por nome (mín. 3 caracteres)...": {
        "en": "Search card by name (min. 3 characters)...",
        "ja_JP": "カード名で検索(3文字以上)…",
        "de_DE": "Karte nach Namen suchen (mind. 3 Zeichen)…",
        "fr_FR": "Rechercher une carte par nom (min. 3 caractères)…",
        "es_419": "Buscar carta por nombre (mín. 3 caracteres)…",
        "es_ES": "Buscar carta por nombre (mín. 3 caracteres)…",
    },
    "Buscar": {
        "en": "Search",
        "ja_JP": "検索",
        "de_DE": "Suchen",
        "fr_FR": "Rechercher",
        "es_419": "Buscar",
        "es_ES": "Buscar",
    },
    "Buscar cartas pelo nome digitado": {
        "en": "Search cards by typed name",
        "ja_JP": "入力した名前でカードを検索",
        "de_DE": "Karten nach dem eingegebenen Namen suchen",
        "fr_FR": "Rechercher des cartes par le nom saisi",
        "es_419": "Buscar cartas por el nombre escrito",
        "es_ES": "Buscar cartas por el nombre escrito",
    },
    "Stop": {
        "en": "Stop",
        "ja_JP": "停止",
        "de_DE": "Stopp",
        "fr_FR": "Arrêter",
        "es_419": "Detener",
        "es_ES": "Detener",
    },
    "Cancelar busca em andamento e exibir só o que já carregou": {
        "en": "Cancel ongoing search and show only what already loaded",
        "ja_JP": "進行中の検索をキャンセルし、既に読み込まれた分のみ表示",
        "de_DE": "Laufende Suche abbrechen und nur das bereits Geladene anzeigen",
        "fr_FR": "Annuler la recherche en cours et n'afficher que ce qui est déjà chargé",
        "es_419": "Cancelar búsqueda en curso y mostrar solo lo ya cargado",
        "es_ES": "Cancelar búsqueda en curso y mostrar solo lo ya cargado",
    },
    "Recarregar última busca": {
        "en": "Reload last search",
        "ja_JP": "最後の検索を再読み込み",
        "de_DE": "Letzte Suche neu laden",
        "fr_FR": "Recharger la dernière recherche",
        "es_419": "Recargar última búsqueda",
        "es_ES": "Recargar la última búsqueda",
    },
    "Filtrar cartas com mecânica EX ou ex": {
        "en": "Filter cards with EX or ex mechanic",
        "ja_JP": "EXまたはex機構のカードを絞り込み",
        "de_DE": "Karten mit EX- oder ex-Mechanik filtern",
        "fr_FR": "Filtrer les cartes avec mécanique EX ou ex",
        "es_419": "Filtrar cartas con mecánica EX o ex",
        "es_ES": "Filtrar cartas con mecánica EX o ex",
    },
    "Filtrar cartas Mega": {
        "en": "Filter Mega cards",
        "ja_JP": "メガカードを絞り込み",
        "de_DE": "Mega-Karten filtern",
        "fr_FR": "Filtrer les cartes Méga",
        "es_419": "Filtrar cartas Mega",
        "es_ES": "Filtrar cartas Mega",
    },
    "Filtrar cartas GX": {
        "en": "Filter GX cards",
        "ja_JP": "GXカードを絞り込み",
        "de_DE": "GX-Karten filtern",
        "fr_FR": "Filtrer les cartes GX",
        "es_419": "Filtrar cartas GX",
        "es_ES": "Filtrar cartas GX",
    },
    "Filtrar cartas V, VMAX e VSTAR": {
        "en": "Filter V, VMAX and VSTAR cards",
        "ja_JP": "V、VMAX、VSTARカードを絞り込み",
        "de_DE": "V-, VMAX- und VSTAR-Karten filtern",
        "fr_FR": "Filtrer les cartes V, VMAX et VSTAR",
        "es_419": "Filtrar cartas V, VMAX y VSTAR",
        "es_ES": "Filtrar cartas V, VMAX y VSTAR",
    },
    "Filtrar Single Prize — cartas sem mecânica especial de múltiplos prêmios": {
        "en": "Filter Single Prize — cards without special multi-prize mechanic",
        "ja_JP": "シングルプライズを絞り込み — 複数サイドの特殊機構を持たないカード",
        "de_DE": "Single Prize filtern — Karten ohne spezielle Mehrfachpreis-Mechanik",
        "fr_FR": "Filtrer Single Prize — cartes sans mécanique spéciale de récompenses multiples",
        "es_419": "Filtrar Single Prize — cartas sin mecánica especial de premios múltiples",
        "es_ES": "Filtrar Single Prize — cartas sin mecánica especial de premios múltiples",
    },
    "Escolher deck": {
        "en": "Choose deck",
        "ja_JP": "デッキを選択",
        "de_DE": "Deck wählen",
        "fr_FR": "Choisir un deck",
        "es_419": "Elegir mazo",
        "es_ES": "Elegir mazo",
    },
    "Ou selecione um deck existente:": {
        "en": "Or select an existing deck:",
        "ja_JP": "または既存のデッキを選択:",
        "de_DE": "Oder wähle ein vorhandenes Deck:",
        "fr_FR": "Ou sélectionnez un deck existant :",
        "es_419": "O seleccioná un mazo existente:",
        "es_ES": "O selecciona un mazo existente:",
    },
    "Buscar carta por nome...": {
        "en": "Search card by name...",
        "ja_JP": "カード名で検索…",
        "de_DE": "Karte nach Namen suchen…",
        "fr_FR": "Rechercher une carte par nom…",
        "es_419": "Buscar carta por nombre…",
        "es_ES": "Buscar carta por nombre…",
    },
    "Carregando...": {
        "en": "Loading...",
        "ja_JP": "読み込み中…",
        "de_DE": "Lade...",
        "fr_FR": "Chargement…",
        "es_419": "Cargando…",
        "es_ES": "Cargando…",
    },
    "Carregando…": {
        "en": "Loading…",
        "ja_JP": "読み込み中…",
        "de_DE": "Lade…",
        "fr_FR": "Chargement…",
        "es_419": "Cargando…",
        "es_ES": "Cargando…",
    },
    "Sem imagem": {
        "en": "No image",
        "ja_JP": "画像なし",
        "de_DE": "Kein Bild",
        "fr_FR": "Pas d'image",
        "es_419": "Sin imagen",
        "es_ES": "Sin imagen",
    },
    "Erro ao carregar\nimagem": {
        "en": "Error loading\nimage",
        "ja_JP": "画像の読み込み\nエラー",
        "de_DE": "Fehler beim Laden\ndes Bildes",
        "fr_FR": "Erreur de chargement\nde l'image",
        "es_419": "Error al cargar\nla imagen",
        "es_ES": "Error al cargar\nla imagen",
    },
    "Clique para fechar": {
        "en": "Click to close",
        "ja_JP": "クリックで閉じる",
        "de_DE": "Zum Schließen klicken",
        "fr_FR": "Cliquez pour fermer",
        "es_419": "Clic para cerrar",
        "es_ES": "Clic para cerrar",
    },
    "Resultados em Torneios  (Limitless TCG):": {
        "en": "Tournament Results  (Limitless TCG):",
        "ja_JP": "トーナメント結果(Limitless TCG):",
        "de_DE": "Turnierergebnisse  (Limitless TCG):",
        "fr_FR": "Résultats de tournoi  (Limitless TCG) :",
        "es_419": "Resultados de torneo  (Limitless TCG):",
        "es_ES": "Resultados de torneo  (Limitless TCG):",
    },
    "+ Adicionar": {
        "en": "+ Add",
        "ja_JP": "+ 追加",
        "de_DE": "+ Hinzufügen",
        "fr_FR": "+ Ajouter",
        "es_419": "+ Agregar",
        "es_ES": "+ Añadir",
    },
    "× máx (4/4)": {
        "en": "× max (4/4)",
        "ja_JP": "× 最大(4/4)",
        "de_DE": "× max (4/4)",
        "fr_FR": "× max (4/4)",
        "es_419": "× máx (4/4)",
        "es_ES": "× máx (4/4)",
    },
    "Pesquisar carta por nome...": {
        "en": "Search card by name...",
        "ja_JP": "カード名で検索…",
        "de_DE": "Karte nach Namen suchen…",
        "fr_FR": "Rechercher une carte par nom…",
        "es_419": "Buscar carta por nombre…",
        "es_ES": "Buscar carta por nombre…",
    },
}


def main():
    locales = ["en", "ja_JP", "de_DE", "fr_FR", "es_419", "es_ES"]
    for loc in locales:
        path = ROOT / "i18n" / f"traducoes_{loc}.json"
        d = json.loads(path.read_text(encoding="utf-8"))
        adicionados = 0
        for src, locs in NOVAS.items():
            if loc in locs and src not in d:
                d[src] = locs[loc]
                adicionados += 1
        path.write_text(json.dumps(d, ensure_ascii=False, indent=4),
                        encoding="utf-8")
        print(f"  {loc}: +{adicionados} entradas (total agora: {len(d)})")


if __name__ == "__main__":
    main()
