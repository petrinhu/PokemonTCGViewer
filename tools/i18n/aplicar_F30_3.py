#!/usr/bin/env python3
"""F30.3 — reescreve conteudo.master.json aplicando templates wiki:
- Conceitual: Definição → Mecânica → Exemplos → Edge cases → Ver também
- Procedimental: Pré-requisitos → Passos → Parâmetros → Resultado → Troubleshooting
- Referência: Resumo → Tabelas → Mensagens → Casos limite → Ver também

Linguagem controlada: sem verbos modais, imperativo direto, sintaxe
booleana em troubleshooting. Adiciona metadados RAG (tipo, tags,
atualizado_em, fontes). Cria 35º nó "glossario".

VGC permanece placeholder (será populado por F30.4)."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "resources" / "help" / "conteudo.master.json"

ATUALIZADO = "2026-04-26"

def card(alias, label):
    return (f'<td style="text-align:center;padding:6px;vertical-align:top;">'
            f'<img src="qrc:/help/{alias}" width="180" /><br>'
            f'<span style="font-size:11px;color:#7F8C8D;">{label}</span></td>')

def linha(triplas):
    cells = "".join(card(a, l) for a, l in triplas)
    return ('<table cellspacing="0" cellpadding="0" '
            'style="margin:8px auto;"><tr>' + cells + '</tr></table>')

def apendices_dict():
    return {
    "apendice.fada": {
        "titulo": "Apêndice: tipo Fada (descontinuado em 2020)",
        "icone": "🧚",
        "tipo": "referencia",
        "tags": ["fada", "tipo", "historico", "reclassificacao"],
        "fontes": ["bulbapedia/Fairy_(TCG)", "pokemon.com/play"],
        "adulto": """<h2>Apêndice: tipo Fada (Fairy)</h2>

<h3>Resumo</h3>
<p>O tipo elemental <b>Fada</b> foi introduzido no Pokémon TCG em
<b>fevereiro de 2014</b> com a expansão XY (era X &amp; Y) e
<b>descontinuado em fevereiro de 2020</b> com o início da era Sword
&amp; Shield. Durante 6 anos, foi o 11º tipo elemental do TCG, com
carta de Energia Básica própria e mecânica única (forte contra Sombrio
e Dragão; fraco contra Metal).</p>

<h3>Contexto histórico no TCG</h3>
<p>O tipo Fada foi introduzido no TCG em <b>fevereiro de 2014</b>
com a expansão XY, acompanhando a era homônima. A motivação era
ampliar a diversidade de combate elemental e oferecer uma resposta
estratégica forte contra o tipo Dragão, então dominante no
metagame.</p>

<p>Em <b>fevereiro de 2020</b>, com o início da era Sword &amp;
Shield, a Pokémon Company optou por <b>retirar Fada do TCG</b> para
simplificar o pool de tipos ativos no formato competitivo e reduzir
o número de combinações de Energia exigidas. Pokémon antes Fada
foram reclassificados conforme tabela abaixo.</p>

<h3>Status atual no TCG</h3>
<ul>
<li><b>Standard:</b> tipo Fada não existe. Pokémon antes Fada estão
reclassificados (lista abaixo).</li>
<li><b>Expandido:</b> cartas Fada antigas (XY até Sun &amp; Moon)
permanecem jogáveis. Carta de Energia Básica Fada permanece em
circulação.</li>
<li><b>GLC e Casual:</b> regras locais aplicam.</li>
</ul>

<h3>Reclassificação dos Pokémon antes Fada</h3>
<p>A maioria absoluta dos Pokémon que eram Fada foi reclassificada
como <b>Psíquico</b> no Standard atual:</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Tipo Fada (2014-2020)</th><th>Tipo atual no TCG</th></tr>
<tr><td>Clefairy / Clefable</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Jigglypuff / Wigglytuff</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Snubbull / Granbull</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Togepi / Togetic / Togekiss</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Mr. Mime / Mr. Rime</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Mime Jr.</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Cleffa</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Igglybuff</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Sylveon</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Gardevoir / Gallade</td><td>Fada (era XY/SuMo)</td><td>Psíquico</td></tr>
<tr><td>Mawile</td><td>Fada</td><td>Psíquico (raramente Metal)</td></tr>
<tr><td>Ralts / Kirlia</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Marill / Azumarill / Azurill</td><td>Fada</td><td>Água</td></tr>
<tr><td>Whimsicott</td><td>Fada</td><td>Planta</td></tr>
<tr><td>Cottonee / Whimsicott</td><td>Fada</td><td>Planta</td></tr>
<tr><td>Klefki</td><td>Fada</td><td>Metal</td></tr>
<tr><td>Carbink</td><td>Fada</td><td>Lutador (tipo Pedra)</td></tr>
<tr><td>Diancie</td><td>Fada</td><td>Lutador</td></tr>
<tr><td>Xerneas</td><td>Fada (Lendário)</td><td>Psíquico</td></tr>
<tr><td>Tapu Koko</td><td>Fada (era SuMo)</td><td>Elétrico</td></tr>
<tr><td>Tapu Lele</td><td>Fada</td><td>Psíquico</td></tr>
<tr><td>Tapu Bulu</td><td>Fada</td><td>Planta</td></tr>
<tr><td>Tapu Fini</td><td>Fada</td><td>Água</td></tr>
<tr><td>Magearna</td><td>Fada</td><td>Metal</td></tr>
<tr><td>Zacian</td><td>(SwSh em diante)</td><td>Metal (Coroado) / Lutador</td></tr>
<tr><td>Zamazenta</td><td>(SwSh em diante)</td><td>Metal (Coroado) / Lutador</td></tr>
<tr><td>Hatenna / Hattrem / Hatterene</td><td>(SwSh em diante)</td><td>Psíquico</td></tr>
<tr><td>Impidimp / Morgrem / Grimmsnarl</td><td>(SwSh em diante)</td><td>Psíquico (raramente Sombrio)</td></tr>
<tr><td>Milcery / Alcremie</td><td>(SwSh em diante)</td><td>Psíquico</td></tr>
<tr><td>Wyrdeer</td><td>(SV em diante)</td><td>Psíquico</td></tr>
</table>

<p>Pokémon de tipo dual (ex.: Gardevoir Psíquico+Fada) tipicamente
mantiveram apenas o tipo Psíquico no TCG após a remoção do Fada.</p>

<h3>Cartas Fada notáveis (formato Expandido)</h3>
<ul>
<li><b>Xerneas BREAK</b> (XY Furious Fists, 2014) — primeira carta
Fada lendária jogável.</li>
<li><b>Gardevoir EX</b> (XY Primal Clash, 2015) — pivô competitivo da
era XY.</li>
<li><b>Sylveon GX</b> (SuMo Guardians Rising, 2017) — meta da era
Sun &amp; Moon.</li>
<li><b>Tapu Lele GX</b> (Guardians Rising, 2017) — uma das cartas mais
impactantes do formato Expandido até hoje.</li>
<li><b>Mega Gardevoir EX</b> (XY Primal Clash, 2015).</li>
</ul>

<h3>Por que importa para construção de deck</h3>
<p>Decks de formato <b>Expandido</b> ainda usam cartas Fada
estrategicamente. Em <b>Standard atual</b>, basta procurar pelo tipo
Psíquico (ou outro tipo da reclassificação) para encontrar versões
modernas do mesmo personagem.</p>

""" + ver_tambem("regras.energia", "regras.ataque_dano", "apendice.tipos_duplos", "glossario"),

        "infantil": """<h2>Apêndice: o tipo Fada 🧚</h2>

<h3>O que aconteceu com a Fada?</h3>
<p>Fada era um tipo especial no TCG entre 2014 e 2020. Ele foi
<b>removido</b> em 2020 quando começou a era Sword &amp; Shield. 😢</p>

<h3>Para onde foram os Pokémon Fada?</h3>
<p>Quase todos viraram <b>Psíquico</b>! 🔮</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Era Fada</th><th>Agora é</th></tr>
<tr><td>Clefairy / Clefable</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Jigglypuff / Wigglytuff</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Sylveon</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Gardevoir</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Togepi / Togekiss</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Mr. Mime</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Marill / Azumarill</td><td>🧚 Fada</td><td>💧 Água</td></tr>
<tr><td>Whimsicott</td><td>🧚 Fada</td><td>🌿 Planta</td></tr>
<tr><td>Klefki</td><td>🧚 Fada</td><td>🛡 Metal</td></tr>
<tr><td>Tapu Koko</td><td>🧚 Fada</td><td>⚡ Elétrico</td></tr>
<tr><td>Tapu Lele</td><td>🧚 Fada</td><td>🔮 Psíquico</td></tr>
<tr><td>Carbink / Diancie</td><td>🧚 Fada</td><td>👊 Lutador</td></tr>
<tr><td>Xerneas</td><td>🧚 Fada lendário</td><td>🔮 Psíquico</td></tr>
</table>

<h3>Posso usar minhas cartas Fada antigas?</h3>
<ul>
<li>❌ Em torneio Padrão: não.</li>
<li>✅ Em torneio Estendido: sim!</li>
<li>✅ Jogando com amigos: claro! 🎉</li>
</ul>"""
    },

    "apendice.tipos_duplos": {
        "titulo": "Apêndice: cartas históricas com mais de 1 tipo no TCG",
        "icone": "🎭",
        "tipo": "referencia",
        "tags": ["multi-tipo", "shining", "crystal", "delta-species", "historico"],
        "fontes": ["bulbapedia/Crystal_Pokémon", "bulbapedia/Shining_Pokémon", "bulbapedia/Delta_Species"],
        "adulto": """<h2>Apêndice: cartas históricas com mais de 1 tipo no TCG</h2>

<h3>Resumo</h3>
<p>O Standard atual atribui exatamente <b>1 tipo elemental</b> a cada
carta. No entanto, ao longo da história do TCG, três categorias
especiais permitiram que uma mesma carta operasse com múltiplos tipos:
<b>Shining Pokémon</b> (2001), <b>Crystal Pokémon</b> (2002-2003) e
<b>Delta Species</b> (2006-2007). Esta seção documenta essas categorias
e o status delas no TCG atual.</p>

<h3>1. Shining Pokémon (Neo Revelation, 2001)</h3>
<p>Sub-categoria introduzida em Neo Revelation. Cartas Shining
apresentavam o Pokémon com <b>cor alternativa</b> e tipo elemental
diferente do esperado. Em vários casos, a carta exibia 2 tipos no
custo de ataque (ex.: Shining Charizard usava Fogo + Sombrio).</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Carta</th><th>Tipo(s)</th><th>Status atual</th></tr>
<tr><td>Shining Charizard</td><td>🔥 Fogo + 🌑 Sombrio (custo de ataque)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Shining Magikarp</td><td>💧 Água</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Shining Mewtwo</td><td>🔮 Psíquico</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Shining Steelix</td><td>🛡 Metal</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
</table>

<h3>2. Crystal Pokémon (Aquapolis e Skyridge, 2002-2003)</h3>
<p>Cartas Holo Rare especiais que <b>mudavam de tipo</b> conforme a
Energia anexada. Cada Crystal Pokémon tinha uma habilidade chamada
"Crystal Type" que permitia ao jogador declarar a carta como um de
3 tipos elementais diferentes.</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Carta</th><th>Tipos selecionáveis</th><th>Status atual</th></tr>
<tr><td>Crystal Charizard (Skyridge)</td><td>🔥 Fogo · ⚡ Elétrico · 💧 Água</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Crystal Lugia (Aquapolis)</td><td>💧 Água · ⚡ Elétrico · ⭐ Incolor</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Crystal Ho-Oh (Skyridge)</td><td>🔥 Fogo · 🔮 Psíquico · 🛡 Metal</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Crystal Celebi (Aquapolis)</td><td>🌿 Planta · 🔮 Psíquico · ⚡ Elétrico</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Crystal Kabutops (Aquapolis)</td><td>👊 Lutador · 💧 Água · 🛡 Metal</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
</table>

<h3>3. δ Species — Delta Species (EX Holon Phantoms ao EX Power Keepers, 2006-2007)</h3>
<p>Subtipo identificado pelo símbolo δ (delta) ao lado do nome do
Pokémon. Pokémon Delta apresentavam um tipo elemental <b>diferente do
tradicional</b> para o personagem (ex.: Charizard δ era Elétrico em
vez de Fogo). Algumas cartas δ Species tinham <b>2 tipos
simultâneos</b>, exigindo Energia de ambos os tipos para certos
ataques.</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Carta</th><th>Tipo(s)</th><th>Status atual</th></tr>
<tr><td>Charizard δ (Holon Phantoms)</td><td>⚡ Elétrico (em vez de Fogo)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Charizard δ (Crystal Guardians)</td><td>🌑 Sombrio (em vez de Fogo)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Mewtwo δ (Crystal Guardians)</td><td>🛡 Metal (em vez de Psíquico)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Dragonite δ EX (Delta Species)</td><td>🔮 Psíquico + 🛡 Metal (custo de ataque dual)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Salamence δ EX</td><td>⚡ Elétrico + 🛡 Metal</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
<tr><td>Holon's Castform (vários)</td><td>Variável (4 versões diferentes)</td><td>Fora de Standard e Expandido. Colecionável.</td></tr>
</table>

<h3>Status no TCG atual</h3>
<p>Nenhuma das três categorias acima é jogável em Standard ou
Expandido atual. Todas saíram de rotação há muitos anos. Permanecem
como cartas colecionáveis de alto valor histórico no mercado de
cartas vintage.</p>

<p>O Standard atual usa exclusivamente o modelo de <b>1 tipo
elemental por carta</b>. Não há previsão de retorno de cartas
multi-tipo nas eras modernas.</p>

<h3>Equivalentes modernos (mesmos personagens, sem multi-tipo)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Personagem</th><th>Versão histórica multi-tipo</th><th>Versão atual no Standard</th></tr>
<tr><td>Charizard</td><td>Shining (Fogo+Sombrio), Crystal (3 tipos), Delta (Elétrico/Sombrio)</td><td>🔥 Fogo (Charizard ex)</td></tr>
<tr><td>Mewtwo</td><td>Shining (Psíquico), Delta (Metal)</td><td>🔮 Psíquico (Mewtwo ex)</td></tr>
<tr><td>Lugia</td><td>Crystal (Água/Elétrico/Incolor)</td><td>⭐ Incolor (Lugia VSTAR / ex)</td></tr>
<tr><td>Ho-Oh</td><td>Crystal (Fogo/Psíquico/Metal)</td><td>🔥 Fogo</td></tr>
<tr><td>Celebi</td><td>Crystal (Planta/Psíquico/Elétrico)</td><td>🌿 Planta</td></tr>
<tr><td>Dragonite</td><td>Delta EX (Psíquico+Metal)</td><td>🐉 Dragão (Dragonite ex/V)</td></tr>
<tr><td>Salamence</td><td>Delta EX (Elétrico+Metal)</td><td>🐉 Dragão</td></tr>
</table>

<h3>Como buscar versões históricas no aplicativo</h3>
<p>Versões históricas (Shining/Crystal/δ) aparecem nos resultados de
busca pelo nome do personagem. O tipo exibido na coluna "Tipo" reflete
o tipo principal impresso na carta. Para identificar Crystal ou Delta,
verifique a expansão de origem (Aquapolis, Skyridge, EX Holon Phantoms,
EX Crystal Guardians, etc.) e o ícone δ no nome quando aplicável.</p>

""" + ver_tambem("regras.energia", "regras.ataque_dano", "apendice.fada", "apendice.historico_regras", "glossario"),

        "infantil": """<h2>Cartas antigas com 2 tipos! 🎭</h2>

<h3>Existiu mesmo cartas com 2 tipos?</h3>
<p>Sim! Faz muito tempo (entre 2001 e 2007), tinham 3 categorias de
cartas especiais que podiam ter <b>mais de 1 tipo</b> ou tipo
diferente do esperado:</p>

<h3>1. Shining Pokémon ✨ (2001)</h3>
<p>Cartas brilhantes com Pokémon de cor alternativa. Algumas usavam
2 tipos no ataque! Por exemplo: <b>Shining Charizard</b> precisava
de Energia 🔥 Fogo + 🌑 Sombrio para atacar!</p>

<h3>2. Crystal Pokémon 💎 (2002-2003)</h3>
<p>Cartas que mudavam de tipo dependendo da Energia anexada! Por
exemplo: <b>Crystal Charizard</b> podia ser 🔥 Fogo, ⚡ Elétrico ou
💧 Água — você escolhia!</p>

<h3>3. Delta Species δ (2006-2007)</h3>
<p>Pokémon com tipo <b>diferente do normal</b>. Por exemplo:
<b>Charizard δ</b> era ⚡ Elétrico em vez de 🔥 Fogo!</p>

<h3>Posso usar essas cartas hoje?</h3>
<ul>
<li>❌ <b>Padrão (torneio):</b> Não!</li>
<li>❌ <b>Estendido:</b> Não!</li>
<li>✅ <b>Coleção:</b> Sim! Valem muito dinheiro! 💰</li>
<li>✅ <b>Brincando com amigos:</b> Pode! 🎉</li>
</ul>

<h3>💡 Curiosidade</h3>
<p>Hoje em dia todo Pokémon no TCG tem <b>só 1 tipo</b>. As cartas
multi-tipo são lembranças do passado! 📜</p>"""
    },

    "apendice.formas_regionais": {
        "titulo": "Apêndice: formas regionais de Pokémon no TCG",
        "icone": "🗺",
        "tipo": "referencia",
        "tags": ["formas-regionais", "alolan", "galarian", "hisuian", "paldean", "paradox"],
        "fontes": ["bulbapedia/Regional_form"],
        "adulto": """<h2>Apêndice: formas regionais de Pokémon no TCG</h2>

<h3>Resumo</h3>
<p>Algumas espécies de Pokémon têm <b>formas regionais</b> — versões
visualmente e tipograficamente distintas da forma original. No TCG,
cada forma regional aparece como uma <b>carta separada</b>, com nome
modificado (sufixo da região) e tipo elemental potencialmente
diferente. Esta seção lista as 5 famílias regionais reconhecidas no
TCG até a data desta documentação.</p>

<h3>Famílias regionais reconhecidas</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Família</th><th>Sufixo no nome da carta</th><th>Apareceu no TCG a partir de</th></tr>
<tr><td>Alolana</td><td>"Alolan [Pokémon]"</td><td>Era Sun &amp; Moon (2017)</td></tr>
<tr><td>Galariana</td><td>"Galarian [Pokémon]"</td><td>Era Sword &amp; Shield (2020)</td></tr>
<tr><td>Hisuiana</td><td>"Hisuian [Pokémon]"</td><td>Era SwSh Astral Radiance (2022)</td></tr>
<tr><td>Paldeana</td><td>"Paldean [Pokémon]"</td><td>Era Scarlet &amp; Violet (2023)</td></tr>
<tr><td>Paradox</td><td>"Iron [...]" / "[...]" antigo</td><td>Era SV (2023). Inclui Iron Hands, Iron Bundle, Great Tusk, etc.</td></tr>
</table>

<h3>Exemplos: forma base vs. forma regional no TCG</h3>

<h4>Família Alolana</h4>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Forma base (tipo TCG)</th><th>Forma Alolana (tipo TCG)</th></tr>
<tr><td>Vulpix / Ninetales</td><td>🔥 Fogo</td><td>💧 Água</td></tr>
<tr><td>Sandshrew / Sandslash</td><td>👊 Lutador</td><td>🛡 Metal</td></tr>
<tr><td>Diglett / Dugtrio</td><td>👊 Lutador</td><td>🛡 Metal</td></tr>
<tr><td>Meowth / Persian</td><td>⭐ Incolor</td><td>🌑 Sombrio</td></tr>
<tr><td>Geodude / Graveler / Golem</td><td>👊 Lutador</td><td>⚡ Elétrico</td></tr>
<tr><td>Grimer / Muk</td><td>🌑 Sombrio</td><td>🌑 Sombrio (mantém)</td></tr>
<tr><td>Exeggutor</td><td>🌿 Planta</td><td>🌿 Planta (mantém)</td></tr>
<tr><td>Marowak (cubone evoluído)</td><td>👊 Lutador</td><td>🔥 Fogo</td></tr>
<tr><td>Raichu</td><td>⚡ Elétrico</td><td>⚡ Elétrico (Alolan ganha 🔮 Psíquico em alguns lançamentos do TCG)</td></tr>
</table>

<h4>Família Galariana</h4>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Forma base (tipo TCG)</th><th>Forma Galariana (tipo TCG)</th></tr>
<tr><td>Meowth (segunda forma regional)</td><td>⭐ Incolor</td><td>🛡 Metal</td></tr>
<tr><td>Ponyta / Rapidash</td><td>🔥 Fogo</td><td>🔮 Psíquico</td></tr>
<tr><td>Slowpoke / Slowbro / Slowking</td><td>💧 Água</td><td>🔮 Psíquico (Slowking-Galarian: 🌑 Sombrio)</td></tr>
<tr><td>Farfetch'd / Sirfetch'd</td><td>⭐ Incolor</td><td>👊 Lutador</td></tr>
<tr><td>Weezing</td><td>🌑 Sombrio</td><td>🌿 Planta</td></tr>
<tr><td>Mr. Mime / Mr. Rime</td><td>🔮 Psíquico</td><td>💧 Água</td></tr>
<tr><td>Articuno / Zapdos / Moltres (Galarian)</td><td>💧 / ⚡ / 🔥 originais</td><td>🔮 Psíquico (Galarian Articuno) · 👊 Lutador (Zapdos) · 🌑 Sombrio (Moltres)</td></tr>
<tr><td>Corsola / Cursola</td><td>💧 Água</td><td>🔮 Psíquico</td></tr>
<tr><td>Yamask / Cofagrigus</td><td>🔮 Psíquico</td><td>👊 Lutador</td></tr>
<tr><td>Zigzagoon / Linoone</td><td>⭐ Incolor</td><td>🌑 Sombrio</td></tr>
<tr><td>Darumaka / Darmanitan</td><td>🔥 Fogo</td><td>💧 Água (Galarian) · 🛡 Metal (Galarian Zen Mode)</td></tr>
<tr><td>Stunfisk</td><td>⚡ Elétrico</td><td>🛡 Metal</td></tr>
</table>

<h4>Família Hisuiana</h4>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Forma base (tipo TCG)</th><th>Forma Hisuiana (tipo TCG)</th></tr>
<tr><td>Growlithe / Arcanine</td><td>🔥 Fogo</td><td>👊 Lutador</td></tr>
<tr><td>Voltorb / Electrode</td><td>⚡ Elétrico</td><td>🌿 Planta</td></tr>
<tr><td>Typhlosion</td><td>🔥 Fogo</td><td>🔮 Psíquico</td></tr>
<tr><td>Qwilfish / Overqwil</td><td>💧 Água</td><td>🌑 Sombrio</td></tr>
<tr><td>Sneasel / Sneasler</td><td>🌑 Sombrio</td><td>👊 Lutador</td></tr>
<tr><td>Samurott</td><td>💧 Água</td><td>🌑 Sombrio</td></tr>
<tr><td>Lilligant</td><td>🌿 Planta</td><td>👊 Lutador</td></tr>
<tr><td>Zorua / Zoroark</td><td>🌑 Sombrio</td><td>🔮 Psíquico</td></tr>
<tr><td>Braviary</td><td>⭐ Incolor</td><td>🔮 Psíquico</td></tr>
<tr><td>Sliggoo / Goodra</td><td>🐉 Dragão</td><td>🛡 Metal</td></tr>
<tr><td>Avalugg</td><td>💧 Água</td><td>👊 Lutador</td></tr>
<tr><td>Decidueye</td><td>🌿 Planta</td><td>👊 Lutador</td></tr>
</table>

<h4>Família Paldeana</h4>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Forma base (tipo TCG)</th><th>Forma Paldeana (tipo TCG)</th></tr>
<tr><td>Tauros (Combat Breed)</td><td>⭐ Incolor</td><td>👊 Lutador</td></tr>
<tr><td>Tauros (Blaze Breed)</td><td>⭐ Incolor</td><td>🔥 Fogo</td></tr>
<tr><td>Tauros (Aqua Breed)</td><td>⭐ Incolor</td><td>💧 Água</td></tr>
<tr><td>Wooper / Clodsire</td><td>💧 Água</td><td>🌑 Sombrio</td></tr>
</table>

<h4>Família Paradox (Past e Future)</h4>
<p>Pokémon Paradox são versões alternativas de espécies conhecidas
trazidas pela mecânica de Tera. Aparecem em duas vertentes:
<b>Ancient/Past</b> (formas pré-históricas, ex.: Great Tusk =
Donphan ancestral) e <b>Future</b> (formas robóticas futuristas,
ex.: Iron Treads = Donphan futurista).</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon Paradox</th><th>Forma original equivalente</th><th>Tipo TCG</th></tr>
<tr><td>Great Tusk (Past)</td><td>Donphan ancestral</td><td>👊 Lutador</td></tr>
<tr><td>Iron Treads (Future)</td><td>Donphan futurista</td><td>🛡 Metal</td></tr>
<tr><td>Scream Tail (Past)</td><td>Jigglypuff ancestral</td><td>🔮 Psíquico</td></tr>
<tr><td>Iron Bundle (Future)</td><td>Delibird futurista</td><td>💧 Água</td></tr>
<tr><td>Brute Bonnet (Past)</td><td>Amoonguss ancestral</td><td>🌑 Sombrio</td></tr>
<tr><td>Iron Hands (Future)</td><td>Hariyama futurista</td><td>👊 Lutador</td></tr>
<tr><td>Flutter Mane (Past)</td><td>Misdreavus ancestral</td><td>🔮 Psíquico</td></tr>
<tr><td>Iron Jugulis (Future)</td><td>Hydreigon futurista</td><td>🌑 Sombrio</td></tr>
<tr><td>Slither Wing (Past)</td><td>Volcarona ancestral</td><td>👊 Lutador</td></tr>
<tr><td>Iron Moth (Future)</td><td>Volcarona futurista</td><td>🔥 Fogo</td></tr>
<tr><td>Sandy Shocks (Past)</td><td>Magneton ancestral</td><td>⚡ Elétrico</td></tr>
<tr><td>Iron Thorns (Future)</td><td>Tyranitar futurista</td><td>⚡ Elétrico</td></tr>
<tr><td>Roaring Moon (Past)</td><td>Salamence ancestral</td><td>🐉 Dragão</td></tr>
<tr><td>Iron Valiant (Future)</td><td>Gardevoir/Gallade futurista</td><td>👊 Lutador</td></tr>
</table>

<h3>Como buscar formas regionais no aplicativo</h3>
<p>Ao buscar pelo nome do Pokémon (ex.: "Vulpix"), o aplicativo
retorna <b>todas as variantes</b> nos resultados. Identifique a forma
desejada por:</p>
<ol>
<li><b>Sufixo no nome:</b> "Alolan Vulpix", "Galarian Slowking",
"Hisuian Decidueye".</li>
<li><b>Expansão de origem:</b> formas Alolanas vêm da era Sun &amp;
Moon; Galarianas, Sword &amp; Shield; Hisuianas, SwSh Astral Radiance
em diante; Paldeanas e Paradox, Scarlet &amp; Violet.</li>
<li><b>Arte da carta:</b> a ilustração mostra a forma específica.</li>
</ol>

<h3>Implicação para construção de deck</h3>
<p>Cada forma regional tem nome canônico distinto da forma base. A
regra de máximo 4 cópias por nome canônico aplica-se separadamente:
você pode ter 4 cópias de "Vulpix" (forma base) E 4 cópias de
"Alolan Vulpix" no mesmo deck — totalizando 8 Vulpix de tipos
diferentes (Fogo + Água).</p>

""" + ver_tambem("decks.regras_construcao", "regras.energia", "apendice.tipos_duplos", "apendice.fada", "glossario"),

        "infantil": """<h2>Apêndice: formas regionais 🗺</h2>

<h3>O que é forma regional?</h3>
<p>Alguns Pokémon têm <b>versões diferentes</b> dependendo da
região onde aparecem. No TCG, cada versão é uma <b>carta separada</b>
com nome diferente!</p>

<h3>5 famílias regionais</h3>
<ul>
<li><b>Alolan</b> 🌴 — vem da era Sun &amp; Moon (2017)</li>
<li><b>Galarian</b> 🏰 — vem da era Sword &amp; Shield (2020)</li>
<li><b>Hisuian</b> 🗻 — vem da era Astral Radiance (2022)</li>
<li><b>Paldean</b> 🌶 — vem da era Scarlet &amp; Violet (2023)</li>
<li><b>Paradox</b> ⏳ — formas antigas (Past) ou futuristas (Future)</li>
</ul>

<h3>Exemplos legais!</h3>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Pokémon</th><th>Forma normal</th><th>Forma regional</th></tr>
<tr><td>Vulpix</td><td>🔥 Fogo</td><td>Alolan: 💧 Água</td></tr>
<tr><td>Meowth</td><td>⭐ Incolor</td><td>Alolan: 🌑 Sombrio · Galarian: 🛡 Metal</td></tr>
<tr><td>Marowak</td><td>👊 Lutador</td><td>Alolan: 🔥 Fogo</td></tr>
<tr><td>Slowpoke</td><td>💧 Água</td><td>Galarian: 🔮 Psíquico</td></tr>
<tr><td>Ponyta</td><td>🔥 Fogo</td><td>Galarian: 🔮 Psíquico</td></tr>
<tr><td>Voltorb</td><td>⚡ Elétrico</td><td>Hisuian: 🌿 Planta</td></tr>
<tr><td>Growlithe</td><td>🔥 Fogo</td><td>Hisuian: 👊 Lutador</td></tr>
<tr><td>Wooper</td><td>💧 Água</td><td>Paldean: 🌑 Sombrio</td></tr>
</table>

<h3>💡 Dica</h3>
<p>Quando buscar pelo nome (exemplo: "Vulpix"), aparecem <b>todas</b>
as versões! Olhe o nome completo da carta para escolher a certa. ✨</p>

<p>Você pode ter 4 cópias de cada forma diferente no mesmo deck!
Por exemplo: 4 Vulpix normais + 4 Alolan Vulpix = 8 Vulpix no
total! 🎉</p>"""
    },

    "apendice.historico_regras": {
        "titulo": "Apêndice: histórico de alterações de regras (1996 → atual)",
        "icone": "📜",
        "tipo": "referencia",
        "tags": ["historico", "regras", "rotacao", "evolucao-mecanica"],
        "fontes": ["bulbapedia/Pokemon_TCG", "pokemon.com/play"],
        "adulto": """<h2>Apêndice: histórico de alterações de regras do TCG</h2>

<h3>Resumo</h3>
<p>Linha do tempo das principais mudanças de regras e mecânicas do
Pokémon TCG desde o lançamento em 1996. As alterações refletem
correções de balanceamento, expansão de mecânicas e adaptação ao
mercado competitivo. As datas referem-se à publicação ocidental
(TPCi); o lançamento japonês original (Media Factory/Creatures)
geralmente ocorreu meses antes.</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Ano</th><th>Era / expansão</th><th>Alteração principal</th></tr>
<tr><td><b>1996 (Japão)</b><br><b>1999 (EUA/EU)</b></td><td>Base Set</td><td>Lançamento original. 102 cartas. Decks de 60 cartas. 6 prêmios. Tipos: Planta, Fogo, Água, Elétrico, Psíquico, Lutador, Incolor.</td></tr>
<tr><td>2000</td><td>Neo Genesis</td><td>Introdução dos tipos <b>Sombrio</b> e <b>Metal</b>. Pokémon "babies" (pré-evoluções).</td></tr>
<tr><td>2002</td><td>Aquapolis / Skyridge</td><td>Cartas "Crystal" — Pokémon multi-tipo. Fim da era WotC.</td></tr>
<tr><td><b>2003</b></td><td>EX Ruby &amp; Sapphire</td><td>Nintendo USA assume publicação. Subtipo <b>EX</b> introduzido (concede 2 prêmios). Atributos modernos como Ruby de Habilidade.</td></tr>
<tr><td>2004</td><td>EX Sandstorm</td><td>Mecânica "Pokémon-ex" como Básico ou Estágio. Energia Especial padronizada.</td></tr>
<tr><td>2007</td><td>Diamond &amp; Pearl</td><td>Início do uso de "Lv.X" (níveis avançados). Primeira rotação Standard formalmente codificada.</td></tr>
<tr><td>2009</td><td>Platinum</td><td>"SP Pokémon" e "Lost Zone" introduzidos.</td></tr>
<tr><td>2011</td><td>Black &amp; White</td><td>Tipo <b>Dragão</b> introduzido (sem carta de Energia Básica). Restrição de Apoiador a 1/turno reforçada. Limite de prêmios mantido em 6.</td></tr>
<tr><td>2013</td><td>Plasma Storm / Plasma Freeze</td><td>Categoria <b>ACE SPEC</b> introduzida (1 por deck) — primeira vez.</td></tr>
<tr><td>2014</td><td>XY (X &amp; Y)</td><td>Tipo <b>Fada</b> introduzido. Pokémon "Mega Evolução" com mecânicas próprias. Reset visual da identidade das cartas.</td></tr>
<tr><td>2015</td><td>XY Furious Fists</td><td>Mecânica de "Tag Team" anunciada (popularizada em 2019).</td></tr>
<tr><td>2017</td><td>Sun &amp; Moon</td><td>Subtipo <b>GX</b> introduzido (concede 2 prêmios; ataque GX limitado a 1/jogo). Energia "Unit" para custos especiais.</td></tr>
<tr><td>2018</td><td>SuMo Crimson Invasion</td><td>Pokémon Tag Team GX (concede 3 prêmios).</td></tr>
<tr><td><b>2020 (fevereiro)</b></td><td>Sword &amp; Shield</td><td>Subtipo <b>V</b> e <b>VMAX</b> introduzidos (V = 2 prêmios; VMAX = 3 prêmios). Tipo <b>Fada removido</b>. Restrições de turno 1: jogador 1 não pode atacar nem jogar Apoiador. Ferramentas Pokémon padronizadas.</td></tr>
<tr><td>2021</td><td>SwSh Brilliant Stars</td><td>Subtipo <b>VSTAR</b> introduzido (evolui de V; concede 2 prêmios + ataque/habilidade VSTAR 1×/jogo).</td></tr>
<tr><td>2022</td><td>SwSh Lost Origin</td><td>"Lost Zone" reintroduzida como zona persistente.</td></tr>
<tr><td><b>2023 (março)</b></td><td>Scarlet &amp; Violet</td><td>Início da era SV. Subtipo <b>ex</b> minúsculo (similar a EX antigo, concede 2 prêmios; mais simples que V/VMAX). Marcas de regulação <b>G</b>, <b>H</b>, <b>I</b>. Mecânica <b>Tera Type</b> introduzida.</td></tr>
<tr><td>2024 (janeiro)</td><td>Paldean Fates</td><td><b>ACE SPEC reintroduzida</b> (após 11 anos sem). Cartas de Pokémon "Shiny".</td></tr>
<tr><td>2024 (maio)</td><td>Twilight Masquerade</td><td>Marca <b>I</b> torna-se atual. Mecânica "Ancient/Future Pokémon" (relacionada a Tera).</td></tr>
<tr><td><b>2025 (abril)</b></td><td>Standard Rotation</td><td>Marcas D, E, F (era SwSh) saem do Standard. Marcas G, H, I permanecem. Era SwSh disponível apenas em Expandido.</td></tr>
<tr><td>2025 (segundo semestre)</td><td>Surging Sparks</td><td>Marca <b>J</b> entra no Standard. Marca <b>G</b> sai na rotação seguinte. Janela passa para H, I, J.</td></tr>
<tr><td><b>2026 (atual)</b></td><td><b>Regras atuais</b></td><td>Standard: marcas <b>H, I, J</b>. Subtipos válidos: Básico, Fase 1, Fase 2, ex, V, VMAX, VSTAR. Tamanho do deck: 60 cartas. Prêmios: 6. ACE SPEC: 1 por deck.</td></tr>
</table>

<h3>Mudanças mecânicas notáveis ao longo do tempo</h3>

<h4>Cálculo de fraqueza</h4>
<ul>
<li><b>Era WotC (1999-2003):</b> +20 fixo.</li>
<li><b>Era EX (2003-2010):</b> ×2 multiplicador.</li>
<li><b>Era BW/XY (2011-2016):</b> +20 ou +30 fixo (varia).</li>
<li><b>Era SuMo+ (2017-presente):</b> ×2 multiplicador (SV: ×2 estável).</li>
</ul>

<h4>Limite de Apoiador</h4>
<ul>
<li><b>Era WotC:</b> sem limite explícito; "Trainer" único tipo.</li>
<li><b>Era EX (2003):</b> Treinador subdividido em Item, Apoiador,
Estádio. Apoiador limitado a 1/turno.</li>
<li><b>Era BW (2011):</b> regra reforçada e codificada.</li>
</ul>

<h4>Restrições do primeiro turno</h4>
<ul>
<li><b>Pré-2020:</b> jogador 1 podia atacar e jogar Apoiador no
primeiro turno (saque inicial = 7 cartas para ambos).</li>
<li><b>2020 em diante (SwSh):</b> jogador 1 NÃO pode atacar nem jogar
Apoiador no primeiro turno.</li>
</ul>

<h4>Mulligan</h4>
<ul>
<li><b>Era WotC:</b> sem compensação ao oponente.</li>
<li><b>Era EX em diante:</b> oponente compra 1 carta extra por
mulligan declarado (acumulativo).</li>
</ul>

<h4>Tipos elementais ativos por era</h4>
<ul>
<li><b>1996-1999:</b> 7 tipos (Planta, Fogo, Água, Elétrico, Psíquico,
Lutador, Incolor).</li>
<li><b>2000-2010:</b> 9 tipos (+ Sombrio, Metal).</li>
<li><b>2011-2013:</b> 10 tipos (+ Dragão).</li>
<li><b>2014-2019:</b> 11 tipos (+ Fada).</li>
<li><b>2020-presente:</b> 10 tipos (- Fada).</li>
</ul>

<h3>Próximas mudanças previstas (especulação informada)</h3>
<ul>
<li><b>2026 H2 (estimado):</b> rotação que remove marca <b>H</b>,
mantendo I, J e nova marca <b>K</b>. Possível introdução de novo
subtipo competitivo para suceder ex/V/VMAX/VSTAR.</li>
<li><b>2026+ (especulativo):</b> tipo Fada permanece sem retorno
oficial anunciado até a data desta documentação.</li>
</ul>

""" + ver_tambem("regras.comecar", "regras.energia", "apendice.fada", "glossario"),

        "infantil": """<h2>Apêndice: histórico de regras 📜</h2>

<h3>Como o jogo mudou ao longo do tempo</h3>

<p>Olha que legal — o Pokémon TCG mudou MUITO desde 1996! 🤯</p>

<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Ano</th><th>O que mudou</th></tr>
<tr><td><b>1996</b> 🇯🇵</td><td>O jogo é lançado no Japão!</td></tr>
<tr><td><b>1999</b> 🌎</td><td>Chega no resto do mundo. 7 tipos no começo.</td></tr>
<tr><td>2000</td><td>Adicionados tipos <b>Sombrio</b> 🌑 e <b>Metal</b> ⚙.</td></tr>
<tr><td>2003</td><td>Aparecem as cartas <b>EX</b> (mais fortes, dão 2 prêmios)!</td></tr>
<tr><td>2011</td><td>Adicionado tipo <b>Dragão</b> 🐉.</td></tr>
<tr><td>2014</td><td>Adicionado tipo <b>Fada</b> 🧚 e Mega Evoluções.</td></tr>
<tr><td>2017</td><td>Aparecem as cartas <b>GX</b> (com ataque especial).</td></tr>
<tr><td><b>2020</b></td><td>Tipo <b>Fada removido</b> 😢. Aparecem cartas <b>V</b> e <b>VMAX</b>!</td></tr>
<tr><td>2021</td><td>Cartas <b>VSTAR</b> chegam!</td></tr>
<tr><td><b>2023</b></td><td>Era <b>Scarlet &amp; Violet</b> começa. Cartas <b>ex</b> (com letras pequenas) substituem V.</td></tr>
<tr><td>2024</td><td><b>ACE SPEC</b> volta depois de 11 anos!</td></tr>
<tr><td><b>2026 (atual!)</b></td><td>🎉 <b>Regras atuais</b>: marcas G, H, I valem no Padrão. Decks de 60 cartas. 6 prêmios. ACE SPEC = 1 por deck.</td></tr>
</table>

<h3>Mudanças importantes</h3>
<ul>
<li>📐 Em 2003, o jogo separou Treinador em <b>Item</b>, <b>Apoiador</b>
e <b>Estádio</b>.</li>
<li>⚠ Em 2020, quem joga primeiro <b>parou de poder atacar</b> no
primeiro turno!</li>
<li>🔋 Quantos tipos? Mudou ao longo do tempo: começou com 7, virou 9,
depois 10, 11, e agora são 10 (Fada saiu).</li>
</ul>

<h3>O que vem aí?</h3>
<ul>
<li>🆕 Em 2025/2026, a marca <b>J</b> deve entrar no Padrão.</li>
<li>❓ Quem sabe o tipo Fada não volta um dia? Ainda não tem aviso!</li>
</ul>"""
    },
    }


TITULOS = {
    "boas_vindas": "Boas-vindas",
    "regras": "Regras de Jogo (TCG)",
    "regras.comecar": "Como começar uma partida",
    "regras.ativo_banco": "Pokémon Ativo e Banco",
    "regras.fases": "Fases do turno",
    "regras.ataque_dano": "Ataque, dano, fraqueza e resistência",
    "regras.recuo": "Recuo e custo de Energia",
    "regras.condicoes": "Condições especiais",
    "regras.trainer": "Cartas de Treinador",
    "regras.evolucao": "Evolução",
    "regras.energia": "Energia básica vs especial",
    "regras.vencer": "Como vencer",
    "pesquisar": "Pesquisar cartas",
    "pesquisar.barra_chips": "Barra de busca e chips de filtro",
    "pesquisar.stop_reload": "Parar e recarregar a busca",
    "pesquisar.lucene": "Busca avançada",
    "aba_carta": "Aba Carta (detalhes)",
    "decks": "Decks",
    "decks.hub": "Lista de decks",
    "decks.deckbuilder": "Montador de decks",
    "decks.regras_construcao": "Regras de construção",
    "decks.tamanho_alvo": "Tamanho-alvo personalizado",
    "decks.sinergia": "Sinergia (pivôs, pontuação)",
    "decks.importar": "Importar deck",
    "decks.exportar": "Exportar deck",
    "vgc": "Pokémon VGC",
    "configuracoes": "Configurações",
    "atalhos": "Atalhos de teclado",
    "creditos": "Créditos e licenças",
    "glossario": "Glossário",
    "apendice.fada": "Apêndice: tipo Fada",
    "apendice.tipos_duplos": "Apêndice: Pokémon de tipo duplo",
    "apendice.historico_regras": "Apêndice: histórico de regras",
}

def ver_tambem(*ids):
    items = "".join(
        f'<li><a href="ajuda://{i}">{TITULOS.get(i, i)}</a></li>'
        for i in ids
    )
    return f'<h3>Ver também</h3><ul>{items}</ul>'


CONTEUDO = {
    "boas_vindas": {
        "tipo": "conceitual",
        "tags": ["introducao", "navegacao"],
        "fontes": [],
        "titulo": "Boas-vindas",
        "icone": "🏠",
        "adulto": """<h2>Bem-vindo ao Pokémon TCG Viewer</h2>

<h3>Definição</h3>
<p>Pokémon TCG Viewer é um aplicativo de desktop para consulta, montagem e
validação de decks do <i>Pokémon Trading Card Game</i>. Cobre as eras
modernas (Sword &amp; Shield e Scarlet &amp; Violet), com integração a
fontes públicas oficiais de dados de cartas e resultados de torneios.</p>

<h3>Estrutura desta ajuda</h3>
<p>A ajuda divide-se em 4 áreas hierárquicas, navegáveis pela árvore à
esquerda:</p>
<ol>
<li><b>Regras de Jogo (TCG)</b> — fundamentos do jogo de cartas.</li>
<li><b>Pesquisar cartas</b> — fluxos de consulta e filtragem.</li>
<li><b>Decks</b> — criação, importação, validação e exportação.</li>
<li><b>Pokémon VGC</b> (Video Game Championships) — espaço reservado
para o módulo competitivo paralelo (em desenvolvimento).</li>
</ol>
<p>Áreas auxiliares: <b>Configurações</b>, <b>Atalhos de teclado</b>,
<b>Glossário</b> e <b>Créditos</b>.</p>

<h3>Modos de leitura</h3>
<p>O alternador <b>Infantil / Adulto</b> no topo desta janela troca a
profundidade do conteúdo:</p>
<ul>
<li><b>Infantil:</b> linguagem acessível para crianças a partir de 6 anos,
com exemplos visuais e frases curtas.</li>
<li><b>Adulto:</b> documentação completa estilo wiki, com tabelas,
edge cases e referências cruzadas.</li>
</ul>

<h3>Acesso rápido</h3>
<p>Pressione <b>F1</b> em qualquer tela do aplicativo para abrir esta
ajuda no contexto correspondente.</p>

""" + ver_tambem("regras", "decks", "pesquisar", "glossario"),

        "infantil": """<h2>Olá! 👋</h2>
<p>Aqui você aprende a usar o aplicativo de cartas Pokémon. 🃏</p>

<h3>O que você encontra</h3>
<ul>
<li>📖 <b>Regras do jogo</b> — como jogar Pokémon TCG.</li>
<li>🔍 <b>Pesquisar cartas</b> — encontrar suas cartas favoritas.</li>
<li>🗂 <b>Decks</b> — montar e organizar baralhos.</li>
<li>🎮 <b>Pokémon VGC</b> — formato competitivo (em breve!).</li>
</ul>

<h3>Como ler esta ajuda</h3>
<p>No topo, escolha entre:</p>
<ul>
<li><b>Infantil</b> (este modo) — explicações simples com emojis.</li>
<li><b>Adulto</b> — explicações detalhadas para quem quer mais.</li>
</ul>

<h3>Truque útil</h3>
<p>💡 Pressione a tecla <b>F1</b> em qualquer tela para abrir esta
ajuda rapidinho!</p>"""
    },

    "regras": {
        "tipo": "conceitual",
        "tags": ["regras", "indice"],
        "fontes": ["pokemon.com/us/pokemon-tcg/about-the-pokemon-tcg/"],
        "titulo": "Regras de Jogo (TCG)",
        "icone": "📖",
        "adulto": """<h2>Regras oficiais do Pokémon TCG</h2>

<h3>Definição</h3>
<p>O <i>Pokémon Trading Card Game</i> é um jogo de cartas para 2 jogadores
publicado pela The Pokémon Company International. Cada jogador monta um
deck de 60 cartas e disputa partidas alternadas em turnos. Vence quem
cumprir uma das condições de vitória descritas em "Como vencer".</p>

<h3>Estrutura desta seção</h3>
<p>Esta seção cobre as regras fundamentais distribuídas em 11 sub-tópicos:</p>
<ol>
<li><b>Como começar uma partida</b> — preparação inicial.</li>
<li><b>Pokémon Ativo e Banco</b> — posicionamento em jogo.</li>
<li><b>Fases do turno</b> — sequência ordenada de ações.</li>
<li><b>Ataque, dano, fraqueza e resistência</b> — combate.</li>
<li><b>Recuo e custo de Energia</b> — troca de Pokémon Ativo.</li>
<li><b>Condições especiais</b> — efeitos de status (5 tipos).</li>
<li><b>Cartas de Treinador</b> — Itens, Apoiadores, Estádios, Ferramentas.</li>
<li><b>Evolução</b> — transformação de Pokémon Básico em Fase 1 e 2.</li>
<li><b>Energia básica vs especial</b> — recursos de combate.</li>
<li><b>Como vencer</b> — condições de fim de partida.</li>
</ol>

<h3>Fonte de referência</h3>
<p>Para o regulamento competitivo completo (formatos Padrão, Estendido e
GLC), consulte a página oficial em <i>pokemon.com</i> da sua região.</p>

""" + ver_tambem("regras.comecar", "regras.vencer", "decks.regras_construcao", "glossario"),

        "infantil": """<h2>Como jogar Pokémon TCG 🎴</h2>

<h3>Resumo</h3>
<p>Pokémon TCG é um jogo de cartas para <b>2 jogadores</b>. Cada um:</p>
<ul>
<li>🃏 Monta um deck de <b>60 cartas</b>.</li>
<li>⚔ Faz batalhas com seus Pokémon contra os do oponente.</li>
<li>🏆 Tenta vencer pegando todos os <b>6 cartões de prêmio</b>!</li>
</ul>

<h3>O que você vai aprender aqui</h3>
<p>Cada item à esquerda explica uma parte do jogo:</p>
<ul>
<li>Como começar uma partida</li>
<li>Onde colocar seus Pokémon</li>
<li>Como atacar</li>
<li>Como evoluir</li>
<li>E muito mais!</li>
</ul>

<p>👉 Clique em qualquer item para aprender. Você também pode trocar
para o modo Adulto para ler explicações com mais detalhes!</p>"""
    },

    "regras.comecar": {
        "tipo": "procedimental",
        "tags": ["preparacao", "mulligan", "setup"],
        "fontes": ["TPCi Rulebook 2024", "bulbapedia/Mulligan_(TCG)"],
        "titulo": "Como começar uma partida",
        "icone": "",
        "adulto": """<h2>Como começar uma partida</h2>

<h3>Pré-requisitos</h3>
<ul>
<li>2 decks oficiais de 60 cartas cada (1 por jogador).</li>
<li>1 moeda padrão (cara/coroa) ou dado de 6 lados.</li>
<li>1 conjunto de marcadores de dano (10 e 50 pontos) por jogador.</li>
<li>1 marcador de Pokémon Ativo (opcional, padrão GX/V/VMAX da era).</li>
</ul>

<h3>Procedimento de abertura (algoritmo)</h3>
<ol>
<li><b>Embaralhe</b> seu deck de 60 cartas. Apresente ao oponente para corte
opcional.</li>
<li><b>Determine o jogador inicial</b> via cara-ou-coroa. O vencedor decide
jogar primeiro ou segundo.</li>
<li><b>Compre 7 cartas</b> da mão inicial.</li>
<li><b>Verifique presença de Pokémon Básico</b> na mão:
  <ul>
  <li>Se existe pelo menos 1 Pokémon Básico, posicione 1 como <b>Pokémon
  Ativo</b> (virado para o oponente, voltado para baixo).</li>
  <li>Se nenhum Pokémon Básico está na mão, declare <b>mulligan</b>
  (procedimento de recompra).</li>
  </ul>
</li>
<li><b>Posicione opcionalmente até 5 Pokémon Básicos no Banco</b>, virados
para baixo.</li>
<li><b>Separe 6 cartas no topo do deck</b> como <b>Cartas de Prêmio</b>,
viradas para baixo, posicionadas à sua esquerda.</li>
<li>Quando ambos os jogadores concluem o setup, vire o Pokémon Ativo e os
do Banco para cima simultaneamente.</li>
<li>O jogador inicial começa o primeiro turno.</li>
</ol>

<h3>Procedimento de mulligan</h3>
<p>Quando a mão inicial de 7 cartas não contém nenhum Pokémon Básico, o
jogador declara <b>mulligan</b> e executa este procedimento:</p>
<ol>
<li>Revele todas as 7 cartas da mão ao oponente para confirmar a
ausência de Básico.</li>
<li>Embaralhe as 7 cartas de volta no deck.</li>
<li>Compre 7 cartas novas.</li>
<li>Verifique novamente: se a nova mão também não tem Básico, declare
mais um mulligan e repita do passo 1.</li>
<li>Quando a mão finalmente contém ao menos 1 Pokémon Básico, prossiga
com o setup normal (posicione o Básico como Ativo, etc.).</li>
</ol>

<h3>Compensação ao oponente (acumulativa)</h3>
<p>Para cada mulligan declarado, o oponente ganha o direito de comprar
<b>1 carta adicional</b> ao final do procedimento. As cartas
adicionais são acumulativas:</p>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Mulligans declarados</th><th>Cartas extras que o oponente compra</th></tr>
<tr><td>1</td><td>1 carta</td></tr>
<tr><td>2</td><td>2 cartas</td></tr>
<tr><td>3</td><td>3 cartas</td></tr>
<tr><td>N</td><td>N cartas</td></tr>
</table>
<p>O oponente decide se aceita as cartas extras ou não (pode dispensar
em torneio para evitar deck-out tardio). Não há limite máximo de
mulligans consecutivos. Em casos extremos (8+ mulligans), o oponente
mantém a opção de dispensar parte ou toda a compensação.</p>

<h3>Exemplo prático</h3>
<p>Caso: o jogador A começa com mão de 7 cartas sem Básico (mulligan 1),
embaralha, compra 7 novas, ainda sem Básico (mulligan 2), embaralha,
compra 7 novas, agora tem 1 Básico. Resultado: 2 mulligans declarados.
O jogador B (oponente) ganha 2 cartas adicionais ao final do setup,
totalizando uma mão inicial de 9 cartas.</p>

<h3>Restrições do primeiro turno</h3>
<ul>
<li>O jogador 1 <b>não pode atacar</b> no primeiro turno (regra
introduzida em 2020).</li>
<li>O jogador 1 <b>não pode jogar Apoiador</b> no primeiro turno.</li>
<li>Pokémon recém-jogado não pode evoluir no mesmo turno (regra de
evolução madura).</li>
</ul>

<h3>Troubleshooting</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>O deck contém menos de 60 cartas.</td><td>O deck é inválido. Adicione cartas até atingir 60.</td></tr>
<tr><td>O deck contém zero Pokémon Básico.</td><td>O deck é inválido. Adicione ao menos 1 Pokémon Básico (recomendado: 8 a 12).</td></tr>
<tr><td>3+ mulligans consecutivos pelo mesmo jogador.</td><td>O oponente acumula 3+ cartas extras. Considere revisar a proporção de Básicos no deck.</td></tr>
</table>

""" + ver_tambem("regras.ativo_banco", "regras.fases", "regras.evolucao", "decks.regras_construcao"),

        "infantil": """<h2>Como começar a jogar 🎬</h2>

<h3>O que você precisa</h3>
<ul>
<li>2 decks de 60 cartas (1 para cada jogador) 🃏</li>
<li>1 moeda 🪙</li>
<li>Marcadores para anotar dano ❤</li>
</ul>

<h3>Passo a passo</h3>
<ol>
<li><b>Embaralhe</b> seu deck.</li>
<li>Joguem <b>cara ou coroa</b>. Quem ganhar escolhe ir primeiro!</li>
<li>Cada um <b>compra 7 cartas</b>. ✋</li>
<li>Coloca <b>1 Pokémon Básico</b> como Ativo (na frente). 💪</li>
<li>Pode colocar até <b>5 Pokémon</b> no Banco (atrás). 🪑</li>
<li>Separa <b>6 cartas</b> de prêmio. 🎁</li>
<li>Vocês viram tudo e o jogo começa! 🎉</li>
</ol>

<h3>Não veio nenhum Pokémon? Mulligan!</h3>
<p>Se na sua mão de 7 cartas não tiver nenhum Pokémon Básico, você
faz um <b>mulligan</b>:</p>
<ol>
<li>Mostra as 7 cartas para o oponente.</li>
<li>Embaralha tudo de volta no deck.</li>
<li>Compra 7 cartas de novo.</li>
<li>Se também não veio Básico, faz outro mulligan e repete!</li>
<li>Quando finalmente vier um Básico, o jogo começa normal.</li>
</ol>

<h3>Prêmio de consolação para o oponente 🍬</h3>
<p>Para <b>cada</b> mulligan que você fizer, o oponente ganha
<b>1 carta extra</b>! Vai acumulando:</p>
<ul>
<li>1 mulligan = oponente compra 1 carta extra</li>
<li>2 mulligans = oponente compra 2 cartas extras</li>
<li>3 mulligans = oponente compra 3 cartas extras</li>
<li>...e assim por diante!</li>
</ul>
<p>💡 Por isso é bom ter <b>vários Pokémon Básicos</b> no deck — uns
8 a 12 — para diminuir as chances de mulligan!</p>

<h3>⚠ Regras importantes do primeiro turno</h3>
<ul>
<li>Quem joga primeiro <b>não pode atacar</b> no primeiro turno.</li>
<li>Quem joga primeiro <b>não pode usar carta de Apoiador</b> no primeiro turno.</li>
<li>Pokémon que acabou de chegar <b>não pode evoluir</b> ainda — espera o próximo turno!</li>
</ul>"""
    },

    "regras.ativo_banco": {
        "tipo": "conceitual",
        "tags": ["pokemon-ativo", "banco", "posicionamento"],
        "fontes": ["TPCi Rulebook 2024"],
        "titulo": "Pokémon Ativo e Banco",
        "icone": "",
        "adulto": """<h2>Pokémon Ativo e Banco</h2>

<h3>Definição</h3>
<p>Em jogo, um jogador mantém Pokémon em duas zonas distintas:</p>
<ul>
<li><b>Posição Ativa</b> (1 Pokémon obrigatório): o Pokémon que ataca,
recebe ataques diretos e cuja queda concede prêmio ao oponente.</li>
<li><b>Banco</b> (até 5 Pokémon): zona de reserva. Pokémon no Banco não
atacam nem recebem dano direto, exceto por efeitos específicos de
ataques ou habilidades que indicam "dano ao Banco".</li>
</ul>

<h3>Mecânica detalhada</h3>
<ol>
<li>O Pokémon Ativo é o único alvo válido para a maioria dos ataques.</li>
<li>O Banco aceita no máximo 5 Pokémon ao mesmo tempo. Se o limite for
atingido, o jogador não joga mais Básicos do banco até abrir espaço.</li>
<li>Quando o Pokémon Ativo é nocauteado (KO), o jogador escolhe um
Pokémon do Banco para promover à posição Ativa imediatamente.</li>
<li>Se o jogador não tem Pokémon no Banco e o Ativo é nocauteado,
o jogador <b>perde</b> a partida (condição "Sem Pokémon em jogo").</li>
<li>Pokémon Básicos podem ser jogados ao Banco diretamente da mão a
qualquer momento durante a fase principal do turno.</li>
<li>Energias e Ferramentas anexadas ao Pokémon permanecem com ele
quando promovido do Banco para Ativo.</li>
</ol>

<h3>Edge cases</h3>
<ul>
<li><b>Recuo:</b> trocar o Pokémon Ativo voluntariamente custa Energia
(ver "Recuo e custo de Energia").</li>
<li><b>Promoção forçada:</b> alguns ataques (ex.: <i>Boss's Orders</i>)
forçam o oponente a trocar seu Ativo por um do Banco escolhido por você.</li>
<li><b>Habilidades passivas no Banco:</b> certas habilidades
(<i>Ability</i>) ativam mesmo do Banco. Sempre consulte o texto da carta.</li>
<li><b>Dano ao Banco:</b> ataques como "Spread Damage" ou "Snipe Damage"
distribuem dano para Pokémon no Banco. Fraqueza e resistência aplicam-se
normalmente.</li>
</ul>

""" + ver_tambem("regras.recuo", "regras.ataque_dano", "regras.vencer"),

        "infantil": """<h2>Pokémon Ativo e Banco 💪🪑</h2>

<h3>O que é cada um?</h3>
<ul>
<li>💪 <b>Pokémon Ativo</b>: 1 Pokémon que está lutando agora.</li>
<li>🪑 <b>Banco</b>: até 5 Pokémon esperando a vez deles.</li>
</ul>

<h3>Como funciona</h3>
<ul>
<li>Só o Pokémon Ativo pode atacar. ⚔</li>
<li>Os do Banco ficam guardando, prontos para entrar.</li>
<li>Se o Ativo for derrotado, você escolhe um do Banco para virar
o novo Ativo. 🔄</li>
<li>Se você não tiver mais Pokémon nenhum (Ativo nem Banco), você
<b>perde</b>! 😱</li>
</ul>

<h3>Truques importantes</h3>
<ul>
<li>Você pode colocar Pokémon Básicos no Banco a qualquer hora no
seu turno. ✨</li>
<li>As Energias coladas no Pokémon vão junto com ele se ele virar
o novo Ativo. 🔋</li>
<li>Alguns ataques fazem dano nos Pokémon do Banco também — fique
de olho!</li>
</ul>"""
    },

    "regras.fases": {
        "tipo": "procedimental",
        "tags": ["turno", "fases", "sequencia"],
        "fontes": ["TPCi Rulebook 2024", "bulbapedia/Turn"],
        "titulo": "Fases do turno",
        "icone": "",
        "adulto": """<h2>Fases do turno</h2>

<h3>Pré-requisitos</h3>
<p>O jogador da vez possui ao menos 1 Pokémon Ativo em jogo. Caso
contrário, a partida termina pela condição "Sem Pokémon em jogo".</p>

<h3>Sequência ordenada do turno</h3>
<ol>
<li><b>Início do turno — efeitos automáticos.</b> Resolva habilidades
e efeitos contínuos marcados como "no início do seu turno". Aplique
condições especiais que cobram entre turnos (Envenenado, Queimado).</li>
<li><b>Compra obrigatória.</b> Compre 1 carta do topo do deck. Se o
deck estiver vazio, a partida termina (perda imediata por
"Sem cartas no deck").</li>
<li><b>Fase principal</b> (ações em ordem livre, repetíveis salvo
indicação):
<ol>
<li>Jogar Pokémon Básicos da mão ao Banco (até preencher 5 vagas).</li>
<li>Evoluir Pokémon em jogo (Básico → Fase 1, Fase 1 → Fase 2). Cada
Pokémon evolui no máximo 1 vez por turno.</li>
<li>Anexar 1 Energia (limite estrito de 1 por turno, exceto efeitos
especiais).</li>
<li>Jogar quantos cartões <b>Item</b> desejar (sem limite).</li>
<li>Jogar 1 carta de <b>Apoiador</b> (limite de 1 por turno).</li>
<li>Jogar 1 carta de <b>Estádio</b> (substitui Estádio em jogo, se
houver).</li>
<li>Anexar 1 <b>Ferramenta Pokémon</b> por Pokémon (sem limite total).</li>
<li>Ativar habilidades disponíveis dos Pokémon em jogo conforme texto
das cartas.</li>
<li>Recuar Pokémon Ativo trocando-o por um do Banco (custo de Energia
descrito em "Recuo").</li>
</ol>
</li>
<li><b>Fase de ataque (opcional).</b> O Pokémon Ativo executa 1 ataque,
contanto que os requisitos de Energia estejam pagos. Resolva dano,
efeitos secundários, condições especiais aplicadas e checagem de KO.</li>
<li><b>Fim do turno — efeitos finais.</b> Aplique efeitos marcados como
"no final do seu turno". Cartas marcadas com duração
"até o fim do próximo turno" decrementam contador.</li>
<li><b>Passa o turno ao oponente.</b></li>
</ol>

<h3>Restrições do primeiro turno do jogo</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Restrição</th><th>Aplica a</th></tr>
<tr><td>Não atacar.</td><td>Apenas jogador 1, primeiro turno.</td></tr>
<tr><td>Não jogar Apoiador.</td><td>Apenas jogador 1, primeiro turno.</td></tr>
<tr><td>Não evoluir Pokémon recém-jogado.</td><td>Ambos jogadores, sempre.</td></tr>
</table>

<h3>Troubleshooting</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>A compra obrigatória esvazia o deck.</td><td>O jogador perde a partida.</td></tr>
<tr><td>Esquece a compra obrigatória.</td><td>Resolva imediatamente ao perceber, antes de outras ações.</td></tr>
<tr><td>Joga 2 Apoiadores no mesmo turno.</td><td>Reverta a segunda jogada. Cada turno aceita apenas 1 Apoiador.</td></tr>
</table>

""" + ver_tambem("regras.ataque_dano", "regras.energia", "regras.trainer", "regras.recuo"),

        "infantil": """<h2>Fases do turno ⏱</h2>

<h3>O que acontece em cada turno?</h3>
<p>Em cada turno você faz coisas em ordem:</p>

<ol>
<li>🌅 <b>Começa o turno</b> — efeitos especiais acontecem.</li>
<li>📥 <b>Compre 1 carta</b> do topo do deck. (Obrigatório!)</li>
<li>🎮 <b>Sua vez de jogar:</b>
  <ul>
  <li>Coloca Pokémon Básico no Banco</li>
  <li>Evolui seus Pokémon</li>
  <li>Cola <b>1 Energia</b> em algum Pokémon</li>
  <li>Joga cartas de <b>Item</b> (quantas quiser!)</li>
  <li>Joga <b>1 Apoiador</b> (só 1 por turno)</li>
  <li>Joga <b>1 Estádio</b> se quiser</li>
  <li>Cola <b>Ferramentas</b> nos Pokémon</li>
  <li>Recua o Ativo se quiser trocar</li>
  </ul>
</li>
<li>⚔ <b>Atacar!</b> O Pokémon Ativo faz 1 ataque (se tiver Energia
suficiente).</li>
<li>🌙 <b>Termina o turno</b> — vez do oponente.</li>
</ol>

<h3>⚠ Regras do primeiro turno</h3>
<ul>
<li>Quem joga primeiro <b>NÃO pode atacar</b> no primeiro turno.</li>
<li>Quem joga primeiro <b>NÃO pode usar Apoiador</b>.</li>
</ul>

<h3>💡 Cuidado!</h3>
<ul>
<li>Se acabarem as cartas do seu deck na hora de comprar, você <b>perde</b>! 📭</li>
<li>Só joga <b>1 Apoiador por turno</b>. 1, não 2!</li>
</ul>"""
    },

    "regras.ataque_dano": {
        "tipo": "conceitual",
        "tags": ["combate", "dano", "fraqueza", "resistencia"],
        "fontes": ["TPCi Rulebook 2024", "bulbapedia/Damage"],
        "titulo": "Ataque, dano, fraqueza e resistência",
        "icone": "",
        "adulto": """<h2>Ataque, dano, fraqueza e resistência</h2>

<h3>Definição</h3>
<p>Combate é a interação primária do jogo. Um Pokémon Ativo executa 1
ataque por turno, dirigido ao Pokémon Ativo do oponente, contanto que
todos os requisitos de Energia do ataque escolhido estejam pagos.</p>

<h3>Mecânica detalhada do ataque</h3>
<ol>
<li><b>Verificar custo de Energia.</b> Cada ataque lista os símbolos de
Energia obrigatórios. O Pokémon Ativo precisa ter, anexadas, Energias
correspondentes (Energia Incolora aceita qualquer tipo).</li>
<li><b>Declarar o ataque.</b> Anuncie qual ataque executa. Aponte o alvo
(default: Pokémon Ativo do oponente).</li>
<li><b>Calcular dano base.</b> O número à direita do nome do ataque é
o dano base.</li>
<li><b>Aplicar fraqueza.</b> Se o tipo do atacante coincide com a
fraqueza do defensor, o dano é <b>multiplicado</b> (era SV: ×2; eras
anteriores: +20 ou +30, conforme época).</li>
<li><b>Aplicar resistência.</b> Se o tipo do atacante coincide com a
resistência do defensor, o dano é <b>reduzido</b> em 30 (era SV) ou
20-30 (eras anteriores).</li>
<li><b>Aplicar efeitos de proteção.</b> Habilidades, Ferramentas e
Estádios podem reduzir, anular ou redirecionar dano.</li>
<li><b>Aplicar dano final.</b> Posicione marcadores de dano no Pokémon
defensor.</li>
<li><b>Resolver efeitos secundários.</b> Texto do ataque pode aplicar
condições especiais, comprar cartas, descartar Energia, mover dano,
etc. Resolva na ordem listada.</li>
<li><b>Verificar nocaute (KO).</b> Se o dano acumulado iguala ou excede
o HP do Pokémon, o defensor é nocauteado: vai para a pilha de descarte
junto com tudo que estava anexado (Energias, Ferramentas, evoluções).
O atacante pega 1 Carta de Prêmio (ou 2 para ex/V/VMAX/VSTAR/EX).</li>
</ol>

<h3>Tabela de fraquezas/resistências (era SV)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Tipo</th><th>Fraqueza típica</th><th>Resistência típica</th></tr>
<tr><td>Planta</td><td>Fogo</td><td>—</td></tr>
<tr><td>Fogo</td><td>Água</td><td>—</td></tr>
<tr><td>Água</td><td>Elétrico</td><td>—</td></tr>
<tr><td>Elétrico</td><td>Lutador</td><td>Metal</td></tr>
<tr><td>Psíquico</td><td>Sombrio / Psíquico</td><td>—</td></tr>
<tr><td>Lutador</td><td>Psíquico</td><td>—</td></tr>
<tr><td>Sombrio</td><td>Lutador / Planta</td><td>—</td></tr>
<tr><td>Metal</td><td>Fogo</td><td>Planta</td></tr>
<tr><td>Dragão</td><td>(varia por carta)</td><td>—</td></tr>
<tr><td>Incolor</td><td>Lutador</td><td>—</td></tr>
<tr><td>Fada<br><i>(descontinuado 2020)</i></td><td>Metal</td><td>Sombrio</td></tr>
</table>
<p><i>Tipo Fada foi descontinuado em 2020 (era Sword &amp; Shield).
Pokémon antes Fada foram reclassificados como Psíquico no Standard
atual. Cartas Fada permanecem em formato Expandido.</i></p>

<h3>Edge cases</h3>
<ul>
<li><b>Dano em si mesmo:</b> Confusão (ao tirar coroa) inflige 30 de dano
no próprio Pokémon, ignorando fraqueza e resistência.</li>
<li><b>Dano direto ao Banco:</b> Ataques de "Spread" e "Snipe" aplicam
fraqueza e resistência normalmente.</li>
<li><b>Múltiplos efeitos de redução:</b> aplicam-se cumulativamente,
mas o dano mínimo é 0 (não negativo).</li>
<li><b>Habilidade que altera tipo:</b> recalcule fraqueza/resistência
contra o novo tipo declarado.</li>
</ul>

<h3>Troubleshooting</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>O ataque não tem Energia suficiente anexada.</td><td>O ataque é inválido. Escolha outro ataque ou passe a fase.</td></tr>
<tr><td>O defensor é Pokémon ex/V/VMAX/VSTAR.</td><td>O nocaute concede 2 Cartas de Prêmio em vez de 1.</td></tr>
<tr><td>Dano final calcula valor negativo.</td><td>O dano aplicado é 0.</td></tr>
</table>

""" + ver_tambem("regras.condicoes", "regras.energia", "regras.recuo", "glossario"),

        "infantil": """<h2>Atacar e fazer dano! ⚔💥</h2>

<h3>Como atacar</h3>
<p>Cada Pokémon tem ataques na carta. Para usar um ataque você precisa
ter Energias coladas no Pokémon. 🔋</p>

<ol>
<li>👀 Olhe o ataque na carta — quantas Energias precisa?</li>
<li>✅ Se você tem essas Energias coladas, pode atacar!</li>
<li>💥 O ataque faz dano no Pokémon Ativo do oponente.</li>
<li>📍 Coloque os marcadores de dano no Pokémon que tomou o golpe.</li>
</ol>

<h3>Fraqueza e resistência</h3>
<p>Cada Pokémon tem um tipo (Fogo, Água, Planta, etc). Alguns tipos
fazem mais dano em outros, outros fazem menos:</p>
<ul>
<li>🔥 <b>Fogo</b> faz dano <b>extra</b> em <b>Planta</b> (fraqueza)</li>
<li>💧 <b>Água</b> faz dano <b>extra</b> em <b>Fogo</b></li>
<li>⚡ <b>Elétrico</b> faz dano <b>extra</b> em <b>Água</b></li>
<li>🛡 Algumas Pokémon têm <b>resistência</b> — tomam <b>menos</b> dano
de certo tipo.</li>
</ul>

<h3>Quando o Pokémon "morre" (KO)</h3>
<p>Quando o dano é igual ou maior que o HP do Pokémon, ele é nocauteado:</p>
<ul>
<li>🪦 Vai para a pilha de descarte com tudo (Energias, Ferramentas).</li>
<li>🏆 Quem nocauteou pega <b>1 Cartão de Prêmio</b>.</li>
<li>💎 Se era um Pokémon especial (ex, V, VMAX, VSTAR), pega <b>2 Cartões</b>!</li>
</ul>

<h3>💡 Dica</h3>
<p>Olhe sempre a fraqueza do oponente — atacar com o tipo certo faz
muito mais dano! 🎯</p>"""
    },

    "regras.recuo": {
        "tipo": "conceitual",
        "tags": ["recuo", "troca", "energia"],
        "fontes": ["TPCi Rulebook 2024"],
        "titulo": "Recuo e custo de Energia",
        "icone": "",
        "adulto": """<h2>Recuo e custo de Energia</h2>

<h3>Definição</h3>
<p>Recuo é a ação voluntária de remover o Pokémon Ativo de combate,
trocando-o por outro do Banco. O custo de recuo é exibido no canto
inferior direito de cada carta de Pokémon, em símbolos de Energia
Incolora.</p>

<h3>Mecânica detalhada</h3>
<ol>
<li><b>Verificar elegibilidade.</b> O recuo está disponível durante a
fase principal do turno do jogador. Cada turno permite no máximo
1 recuo voluntário.</li>
<li><b>Verificar disponibilidade do Banco.</b> O recuo exige ao menos
1 Pokémon no Banco para ocupar a posição Ativa.</li>
<li><b>Pagar o custo.</b> Descarte da Energia anexada ao Pokémon Ativo
o número de Energias indicado pelo custo. Energias de qualquer tipo
satisfazem o custo de Incolor.</li>
<li><b>Trocar de posição.</b> Mova o Pokémon Ativo para o Banco com
toda a Energia restante, contadores de dano, condições especiais,
Ferramentas e evoluções.</li>
<li><b>Promover do Banco.</b> Escolha 1 Pokémon do Banco e mova-o para
a posição Ativa. Toda Energia, Ferramentas e contadores acompanham.</li>
<li><b>Curar condições especiais.</b> O recuo <b>cura todas as condições
especiais</b> (Adormecido, Confuso, Paralisado, Envenenado, Queimado)
do Pokémon recuado. Contadores de dano permanecem.</li>
</ol>

<h3>Custo zero (Recuo Livre)</h3>
<p>Pokémon com custo de recuo "0" não pagam Energia. O recuo é
instantâneo e ainda cura condições especiais.</p>

<h3>Edge cases</h3>
<ul>
<li><b>Paralisia bloqueia recuo:</b> Pokémon Paralisado não recua
voluntariamente. Aguarde a paralisia ser curada (no fim do próximo turno
do oponente).</li>
<li><b>Adormecimento bloqueia recuo:</b> Pokémon Adormecido não recua.
Cura ao tirar cara em moeda no início do próprio turno.</li>
<li><b>Cartas que reduzem custo:</b> efeitos como <i>Switch</i>,
<i>Escape Rope</i>, <i>Energy Switch</i> ou Ferramentas específicas
podem permitir trocas sem pagar custo de recuo (consideradas
"trocas", não "recuos").</li>
<li><b>Trocas forçadas:</b> efeitos do oponente que retiram seu Ativo
não pagam custo nem contam como recuo voluntário.</li>
</ul>

<h3>Troubleshooting</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>O Pokémon Ativo está Paralisado.</td><td>O recuo está bloqueado. Use carta como <i>Switch</i> para trocar sem recuar.</td></tr>
<tr><td>O Banco está vazio.</td><td>O recuo está bloqueado. Sem alternativa, mantenha o Ativo em jogo.</td></tr>
<tr><td>A Energia anexada não cobre o custo de recuo.</td><td>O recuo voluntário é inválido. Use carta de troca ou aguarde mais Energia.</td></tr>
</table>

""" + ver_tambem("regras.condicoes", "regras.ativo_banco", "regras.energia"),

        "infantil": """<h2>Trocar de Pokémon — Recuo 🔄</h2>

<h3>O que é recuo?</h3>
<p>Recuo é trocar seu Pokémon Ativo por outro do Banco. Útil quando
seu Ativo está machucado ou em desvantagem!</p>

<h3>Como recuar</h3>
<ol>
<li>Olhe o <b>custo de recuo</b> no canto da carta (símbolos de Energia).</li>
<li>Descarte a quantidade de Energia que o custo pede. 💧</li>
<li>O Pokémon Ativo vai para o Banco. 🪑</li>
<li>Escolha 1 Pokémon do Banco para virar o novo Ativo. 💪</li>
<li>🎉 <b>BÔNUS:</b> o recuo cura todas as condições especiais
(Adormecido, Confuso, Queimado, Envenenado, Paralisado)!</li>
</ol>

<h3>Recuo grátis</h3>
<p>Alguns Pokémon têm custo de recuo <b>zero</b> — você troca sem
pagar nada! ✨</p>

<h3>⚠ Atenção</h3>
<ul>
<li>Só pode recuar <b>1 vez por turno</b>.</li>
<li>Se o Pokémon está <b>Paralisado</b> ou <b>Adormecido</b>, ele não
pode recuar! Use cartas como Switch ou espere passar.</li>
<li>Se o Banco está vazio, não tem como recuar.</li>
</ul>"""
    },

    "regras.condicoes": {
        "tipo": "referencia",
        "tags": ["condicoes-especiais", "status", "adormecido", "queimado"],
        "fontes": ["bulbapedia/Special_Condition", "TPCi Rulebook 2024"],
        "titulo": "Condições especiais",
        "icone": "",
        "adulto": """<h2>Condições especiais (status)</h2>

<h3>Resumo</h3>
<p>Condições especiais são efeitos persistentes aplicados ao Pokémon
Ativo (raramente ao Banco). Marcam o Pokémon com efeitos negativos que
permanecem até serem curados. O TCG reconhece <b>5 condições</b>:
Adormecido, Confuso, Paralisado, Envenenado e Queimado.</p>

<h3>Tabela de condições</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Condição</th><th>Efeito</th><th>Cura</th></tr>
<tr>
<td><b>Adormecido</b></td>
<td>O Pokémon não ataca nem recua.</td>
<td>No início do próprio turno, jogue moeda. Cara: cura. Coroa: continua adormecido.</td>
</tr>
<tr>
<td><b>Confuso</b></td>
<td>Ao declarar ataque, jogue moeda. Coroa: ataque falha e o Pokémon recebe 30 de dano em si mesmo (sem fraqueza/resistência).</td>
<td>Recuo, evolução, ou efeito específico de carta cura.</td>
</tr>
<tr>
<td><b>Paralisado</b></td>
<td>O Pokémon não ataca nem recua.</td>
<td>Cura automaticamente no fim do próximo turno do oponente.</td>
</tr>
<tr>
<td><b>Envenenado</b></td>
<td>Entre os turnos, o Pokémon recebe 10 de dano por marcador de veneno.</td>
<td>Recuo, evolução, ou efeito de carta. Permanece indefinidamente.</td>
</tr>
<tr>
<td><b>Queimado</b></td>
<td>Entre os turnos, jogue moeda. Coroa: 20 de dano. Cara: cura.</td>
<td>Cura por moeda (acima), recuo, evolução ou efeito específico.</td>
</tr>
</table>

<h3>Mensagens do sistema</h3>
<p>O aplicativo exibe ícones de condição especial sobre a carta no
Deckbuilder e na Aba Carta:</p>
<ul>
<li>💤 Adormecido</li>
<li>❓ Confuso</li>
<li>⚡ Paralisado</li>
<li>☠ Envenenado</li>
<li>🔥 Queimado</li>
</ul>

<h3>Casos limite (interações)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Combinação</th><th>Resultado</th></tr>
<tr><td>Adormecido + nova condição que substitui (Paralisado, Confuso, Queimado).</td><td>Apenas a nova condição permanece. Adormecido cura.</td></tr>
<tr><td>Confuso + Paralisado.</td><td>Apenas Paralisado permanece (regra de mutação de condição).</td></tr>
<tr><td>Envenenado + Queimado.</td><td>Coexistem. Aplique ambos os efeitos entre turnos.</td></tr>
<tr><td>Recuo de Pokémon condicionado.</td><td>Cura todas as condições do Pokémon recuado.</td></tr>
<tr><td>Evolução de Pokémon condicionado.</td><td>Cura todas as condições.</td></tr>
<tr><td>Pokémon nocauteado durante condição.</td><td>O nocaute é resolvido normalmente. Marcadores de dano e condições não persistem após KO.</td></tr>
</table>

""" + ver_tambem("regras.recuo", "regras.evolucao", "regras.ataque_dano"),

        "infantil": """<h2>Condições especiais 🤕</h2>

<h3>O que são?</h3>
<p>Condições especiais são "doenças" que afetam o Pokémon. Tem 5
tipos diferentes:</p>

<h3>As 5 condições</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Condição</th><th>O que faz</th><th>Como cura</th></tr>
<tr><td>💤 Adormecido</td><td>O Pokémon não pode atacar nem recuar (está dormindo!).</td><td>Joga uma moeda no começo do seu turno. Cara → acorda! 🌅</td></tr>
<tr><td>❓ Confuso</td><td>Quando vai atacar, joga moeda. Coroa → o ataque falha e o Pokémon se machuca!</td><td>Recuar ou evoluir. 🔄</td></tr>
<tr><td>⚡ Paralisado</td><td>O Pokémon não pode atacar nem recuar.</td><td>Passa sozinho no próximo turno do oponente.</td></tr>
<tr><td>☠ Envenenado</td><td>O Pokémon toma 10 de dano entre os turnos.</td><td>Recuar ou evoluir.</td></tr>
<tr><td>🔥 Queimado</td><td>Joga moeda entre os turnos. Coroa → 20 de dano. Cara → cura!</td><td>Recuar ou evoluir, ou tirar cara na moeda.</td></tr>
</table>

<h3>💡 Truque</h3>
<p>Recuar e evoluir <b>curam todas as condições</b>. Lembre disso! 🩹</p>"""
    },

    "regras.trainer": {
        "tipo": "referencia",
        "tags": ["treinador", "item", "apoiador", "estadio", "ace-spec"],
        "fontes": ["pokemon.com/us/pokemon-tcg/about-the-pokemon-tcg/cards/trainer/", "bulbapedia/Trainer_card"],
        "titulo": "Cartas de Treinador",
        "icone": "",
        "adulto": """<h2>Cartas de Treinador (Trainer Cards)</h2>

<h3>Resumo</h3>
<p>Cartas de Treinador representam ações estratégicas do jogador.
Dividem-se em 5 subtipos com regras de uso distintas. Treinadores
permanecem na pilha de descarte após uso, exceto Estádios e
Ferramentas (que ficam em jogo até substituição ou descarte).</p>

<h3>Tabela de subtipos</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Subtipo</th><th>Limite/turno</th><th>Persistência</th><th>Exemplo</th></tr>
<tr>
<td><b>Item</b></td>
<td>Sem limite</td>
<td>Vai para descarte após uso</td>
<td>Nest Ball, Ultra Ball, Energy Search</td>
</tr>
<tr>
<td><b>Apoiador</b></td>
<td>1 por turno</td>
<td>Vai para descarte após uso</td>
<td>Iono, Boss's Orders, Professor's Research</td>
</tr>
<tr>
<td><b>Estádio</b></td>
<td>1 por turno</td>
<td>Permanece em jogo até substituído por novo Estádio ou efeito de descarte</td>
<td>Path to the Peak, Town Store</td>
</tr>
<tr>
<td><b>Ferramenta Pokémon</b></td>
<td>Sem limite total (1 por Pokémon)</td>
<td>Anexada a Pokémon, persiste em jogo</td>
<td>Defiance Band, Forest Seal Stone</td>
</tr>
<tr>
<td><b>ACE SPEC</b><br>(subtipo de Item)</td>
<td>Sem limite por turno (mas <b>1 por deck</b>)</td>
<td>Vai para descarte após uso</td>
<td>Master Ball, Hero's Cape, Maximum Belt</td>
</tr>
</table>

<h3>Mecânica de uso</h3>
<ol>
<li><b>Item:</b> jogue da mão e resolva o efeito imediatamente. Item
não usa Pokémon como custo (a menos que o texto especifique).</li>
<li><b>Apoiador:</b> jogue da mão. Apenas 1 Apoiador por turno.
Restrição estrita do jogador 1: zero Apoiadores no primeiro turno do
jogo.</li>
<li><b>Estádio:</b> jogue da mão para a área central da mesa. Se já
existe um Estádio em jogo (do mesmo ou do oponente), o anterior é
descartado. O efeito do Estádio aplica-se a ambos os jogadores
simultaneamente.</li>
<li><b>Ferramenta Pokémon:</b> anexe a um Pokémon em jogo (Ativo ou
Banco). 1 Ferramenta por Pokémon. Permanece com o Pokémon até efeito
remover. Se o Pokémon é nocauteado, a Ferramenta vai para descarte
junto.</li>
<li><b>ACE SPEC:</b> obedece todas as regras de Item. Adicionalmente,
o deck inteiro contém <b>no máximo 1 ACE SPEC</b>. Validador do
aplicativo verifica esta regra automaticamente.</li>
</ol>

<h3>Mensagens do sistema (validador)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Cenário</th><th>Mensagem</th></tr>
<tr><td>Deck contém 2 ou mais ACE SPEC.</td><td>"Limite de 1 carta ACE SPEC por deck excedido"</td></tr>
<tr><td>Treinador fora da regulação Standard atual.</td><td>"Carta [nome] está fora da regulação atual"</td></tr>
</table>

<h3>Casos limite</h3>
<ul>
<li><b>Estádio que descarta a si mesmo:</b> alguns Estádios têm efeito
contínuo + autodestruição em condição específica (raro).</li>
<li><b>Ferramentas que mudam de dono:</b> via efeitos como troca de
Pokémon, a Ferramenta acompanha o Pokémon, não o jogador.</li>
<li><b>ACE SPEC em era anterior:</b> categoria reintroduzida em 2024
(Paldean Fates). Cartas ACE SPEC antigas (2013-2014) seguem regras
históricas em formato Expandido.</li>
</ul>

""" + ver_tambem("decks.regras_construcao", "regras.fases", "glossario"),

        "infantil": """<h2>Cartas de Treinador 🎓</h2>

<h3>5 tipos diferentes</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Tipo</th><th>O que faz</th></tr>
<tr><td>📦 <b>Item</b></td><td>Você pode jogar quantos quiser por turno!</td></tr>
<tr><td>👤 <b>Apoiador</b></td><td>Só <b>1 por turno</b>. Costuma ter efeito muito forte.</td></tr>
<tr><td>🏟 <b>Estádio</b></td><td>Fica na mesa e afeta os 2 jogadores. Só 1 por vez.</td></tr>
<tr><td>🧰 <b>Ferramenta</b></td><td>Cola num Pokémon. 1 Ferramenta por Pokémon.</td></tr>
<tr><td>⭐ <b>ACE SPEC</b></td><td>Carta especial. Você só pode ter <b>1</b> no deck inteiro!</td></tr>
</table>

<h3>Como usar</h3>
<ol>
<li>Pegue a carta da mão.</li>
<li>Mostre para o oponente e fale o que faz.</li>
<li>Resolva o efeito.</li>
<li>Vai para a pilha de descarte (Estádio e Ferramenta ficam na mesa).</li>
</ol>

<h3>⚠ Cuidado!</h3>
<ul>
<li>Só <b>1 Apoiador por turno</b>! Não esqueça.</li>
<li>Só <b>1 ACE SPEC no deck inteiro</b>!</li>
<li>Quem joga primeiro não usa Apoiador no primeiro turno.</li>
</ul>"""
    },

    "regras.evolucao": {
        "tipo": "conceitual",
        "tags": ["evolucao", "rare-candy", "estagios"],
        "fontes": ["bulbapedia/Evolution_card"],
        "titulo": "Evolução",
        "icone": "",
        "adulto": """<h2>Evolução</h2>

<h3>Definição</h3>
<p>Evolução é a transformação de um Pokémon em jogo para uma versão
mais poderosa do mesmo personagem. Existem 3 estágios na linha
evolutiva padrão:</p>
<ul>
<li><b>Básico</b>: ponto de partida. O único estágio jogável
diretamente da mão para o Banco.</li>
<li><b>Fase 1</b>: evolui de um Básico específico.</li>
<li><b>Fase 2</b>: evolui de uma Fase 1 específica.</li>
</ul>

<h3>Mecânica detalhada</h3>
<ol>
<li>A carta de evolução nomeia explicitamente o Pokémon do qual evolui
(texto: "Evolui de [Nome]").</li>
<li>Jogue a evolução sobre o Pokémon nomeado (em Ativo ou Banco). A
nova carta vai por cima; a anterior permanece embaixo.</li>
<li><b>Cada Pokémon evolui no máximo 1 vez por turno</b>. Para sair de
Básico até Fase 2 leva no mínimo 2 turnos (Básico → Fase 1 turno N,
Fase 1 → Fase 2 turno N+1), exceto via Rare Candy.</li>
<li><b>Restrição de "evolução madura":</b> um Pokémon recém-jogado (no
mesmo turno) não evolui. Aguarde o próximo turno.</li>
<li>O jogador 1 não evolui no primeiro turno do jogo.</li>
<li>HP, Energias anexadas, Ferramentas e contadores de dano persistem
ao evoluir.</li>
<li><b>Evolução cura todas as condições especiais</b> do Pokémon
evoluído.</li>
<li>Habilidades e ataques da evolução substituem os da forma anterior
(usa-se a carta no topo).</li>
</ol>

<h3>Linha evolutiva exemplo</h3>
""" + linha([
    ("imagens/charizard_charmander.png", "Charmander<br>(Básico)"),
    ("imagens/charizard_charmeleon.png", "Charmeleon<br>(Fase 1)"),
    ("imagens/charizard_evolucao.png", "Charizard<br>(Fase 2)"),
]) + """
<p>Charmander é Básico (jogado da mão). No próximo turno após Charmander
estar em jogo, joga-se Charmeleon sobre ele. No turno seguinte, joga-se
Charizard sobre Charmeleon.</p>

<h3>Atalho via Rare Candy</h3>
<p>A carta Item <i>Rare Candy</i> permite pular Fase 1 e evoluir
diretamente Básico → Fase 2. Aplica-se mesmo a Pokémon que jogou
Básico no mesmo turno (mas não no primeiro turno do jogador 1).</p>

<h3>Variantes modernas (subtipos)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Subtipo</th><th>Estágio típico</th><th>Prêmios concedidos</th></tr>
<tr><td>EX (era moderna SV: "ex" minúsculo)</td><td>Básico, Fase 1 ou Fase 2</td><td>2 Cartas de Prêmio</td></tr>
<tr><td>V</td><td>Básico</td><td>2 Cartas de Prêmio</td></tr>
<tr><td>VMAX</td><td>Evolui de V</td><td>3 Cartas de Prêmio</td></tr>
<tr><td>VSTAR</td><td>Evolui de V</td><td>2 Cartas de Prêmio + ataque/habilidade VSTAR (1 vez por jogo)</td></tr>
<tr><td>GX (era anterior)</td><td>Básico ou Fase</td><td>2 Cartas de Prêmio</td></tr>
</table>

<h3>Casos limite</h3>
<ul>
<li><b>Devolução para a mão:</b> efeitos como <i>Boss's Orders</i> não
desfazem evolução. Mas cartas que retornam Pokémon à mão (<i>Switch
Cart</i>) levam todas as evoluções juntas.</li>
<li><b>Evolução em jogador 1 turno 1:</b> proibida. Aguardar turno 2.</li>
<li><b>Pokémon ex/V não evolui de Pokémon comum:</b> a relação evolutiva
respeita o subtipo. Ex.: Charizard ex evolui de Charmeleon (qualquer);
Charizard VMAX evolui apenas de Charizard V.</li>
</ul>

<h3>Troubleshooting</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>Pokémon não tem o predecessor correto em jogo.</td><td>A evolução é inválida. Aguarde ou redirecione a estratégia.</td></tr>
<tr><td>Pokémon Básico jogado no mesmo turno.</td><td>Evolução bloqueada. Aguarde o próximo turno (ou use Rare Candy se aplicável).</td></tr>
<tr><td>Tenta evoluir 2× no mesmo turno (mesmo Pokémon).</td><td>A segunda evolução é inválida. Limite estrito de 1 evolução por Pokémon por turno.</td></tr>
</table>

""" + ver_tambem("regras.condicoes", "regras.ataque_dano", "decks.regras_construcao"),

        "infantil": """<h2>Evolução 🌱➡🔥</h2>

<h3>O que é evoluir?</h3>
<p>Evoluir é seu Pokémon ficar mais forte e mudar de forma!
Charmander vira Charmeleon vira Charizard! 🐲</p>

<h3>Os 3 estágios</h3>
<ul>
<li>🥚 <b>Básico</b> — jogado direto da mão para o Banco.</li>
<li>🐾 <b>Fase 1</b> — colocado em cima de um Básico.</li>
<li>👑 <b>Fase 2</b> — colocado em cima de uma Fase 1.</li>
</ul>

<h3>Linha evolutiva — Charizard!</h3>
""" + linha([
    ("imagens/charizard_charmander.png", "Charmander 🥚"),
    ("imagens/charizard_charmeleon.png", "Charmeleon 🐾"),
    ("imagens/charizard_evolucao.png", "Charizard 🔥"),
]) + """

<h3>Como evoluir</h3>
<ol>
<li>O Pokémon tem que estar em jogo desde o turno passado (não pode
acabar de chegar).</li>
<li>Jogue a evolução em cima dele.</li>
<li>🎉 As Energias e Ferramentas continuam coladas!</li>
<li>🩹 <b>BÔNUS:</b> evoluir cura todas as condições especiais!</li>
</ol>

<h3>⚡ Truque rápido — Rare Candy</h3>
<p>A carta <b>Rare Candy</b> deixa você pular a Fase 1 e ir direto
de Básico para Fase 2! 🚀</p>

<h3>⚠ Lembre-se</h3>
<ul>
<li>Cada Pokémon só evolui <b>1 vez por turno</b>.</li>
<li>Quem joga primeiro <b>não pode evoluir no primeiro turno</b>.</li>
</ul>"""
    },

    "regras.energia": {
        "tipo": "conceitual",
        "tags": ["energia", "basica", "especial", "tipos"],
        "fontes": ["bulbapedia/Energy_card"],
        "titulo": "Energia básica vs especial",
        "icone": "",
        "adulto": """<h2>Energia: básica vs especial</h2>

<h3>Definição</h3>
<p>Energia é o recurso necessário para executar ataques. Cada ataque
lista os símbolos de Energia obrigatórios em seu custo. O jogador
anexa <b>1 Energia da mão por turno</b> a um Pokémon em jogo
(Ativo ou Banco), salvo efeitos especiais.</p>

<h3>Tipos de Energia</h3>

<h4>Tipos elementais ao longo da história do TCG</h4>
<p>11 tipos no total. Os 8 primeiros têm carta de Energia Básica
correspondente e estão ativos no Standard atual:</p>
<ul>
<li>🌿 <b>Planta</b> — ativo no Standard atual.</li>
<li>🔥 <b>Fogo</b> — ativo no Standard atual.</li>
<li>💧 <b>Água</b> — ativo no Standard atual.</li>
<li>⚡ <b>Elétrico</b> — ativo no Standard atual.</li>
<li>🔮 <b>Psíquico</b> — ativo no Standard atual.</li>
<li>👊 <b>Lutador</b> — ativo no Standard atual.</li>
<li>🌑 <b>Sombrio</b> — ativo no Standard atual.</li>
<li>⚙ <b>Metal</b> — ativo no Standard atual.</li>
<li><img src="qrc:/tipos/Colorless.png" width="20" height="20" />
<b>Incolor</b> — categoria neutra. Pokémon como Eevee, Snorlax,
Pidgey, Rattata, Meowth e Furret pertencem a esta categoria no TCG.
<b>Não existe carta de Energia Básica Incolora</b> — o símbolo
neutro no custo de ataque é satisfeito por qualquer tipo de Energia
anexada (básica ou especial).</li>
<li>🧚 <b>Fada</b> — <b>descontinuada em 2020</b> (era Sword &amp;
Shield). Cartas Fada existentes permanecem jogáveis em formato
Expandido. Pokémon antes de tipo Fada (Sylveon, Gardevoir, Mr. Mime,
Clefairy) foram reclassificados como Psíquico no Standard atual.</li>
<li>🐉 <b>Dragão</b> — sem carta de Energia Básica correspondente.
Ataques de Pokémon Dragão exigem combinações de outras Energias
(tipicamente 2 ou 3 tipos diferentes).</li>
</ul>

<p><b>Característica:</b> sem texto de efeito. Apenas provê 1 unidade
de Energia do tipo correspondente. <b>Pode ser incluída em quantidade
ilimitada</b> no deck.</p>

<h4>Energia Especial</h4>
<p>Cartas de Energia com texto de efeito adicional. Provê energia +
bônus (cura, escudo, dano extra, mudança de tipo, etc.). Segue regra
normal de <b>máximo 4 cópias por nome canônico</b> no deck.</p>

<p>Exemplos comuns:</p>
<ul>
<li><i>Double Turbo Energy</i> (provê 2 Incolor + reduz dano em 20)</li>
<li><i>Capture Energy</i> (busca um Básico ao ser anexada)</li>
<li><i>Reversal Energy</i> (provê combinação se Pokémon tem 3+ contadores
de dano)</li>
<li><i>Jet Energy</i> (provê 1 Incolor + permite trocar Pokémon Ativo)</li>
</ul>

<h3>Energia Incolora</h3>
<p>Símbolo ⭐ no custo de ataque. Aceita <b>qualquer tipo</b> de Energia
(básica ou especial). Não existe carta "Energia Básica Incolora" — o
símbolo Incolor sempre é satisfeito por outras Energias.</p>

<h3>Anexação por turno</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Regra</th><th>Detalhe</th></tr>
<tr><td>Limite por turno</td><td>1 Energia anexada da mão.</td></tr>
<tr><td>Efeitos que adicionam anexações</td><td>Habilidades específicas (ex.: Magnezone <i>Magnetic Charge</i>) ou cartas como <i>Energy Switch</i> permitem mover Energias já em jogo sem usar a anexação do turno.</td></tr>
<tr><td>Energia anexada não retorna à mão por escolha</td><td>Apenas efeitos específicos (descarte forçado, retorno) tiram Energia de Pokémon em jogo.</td></tr>
</table>

<h3>Casos limite</h3>
<ul>
<li><b>Esquecer de anexar:</b> a anexação do turno é facultativa. Se
não usada, perde-se a oportunidade do turno (não acumula).</li>
<li><b>Energia em Pokémon nocauteado:</b> vai para descarte junto com
o Pokémon.</li>
<li><b>Energia Especial conta como qual tipo?</b> Conta como Incolor
para custos genéricos, ou como o tipo declarado no texto. Sempre
verifique o texto da carta.</li>
</ul>

<h3>Mensagens do validador</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Cenário</th><th>Resultado</th></tr>
<tr><td>Deck com 30 Energias Fogo Básicas.</td><td>Válido. Energias básicas não têm limite.</td></tr>
<tr><td>Deck com 5 cópias de <i>Double Turbo Energy</i>.</td><td>Inválido. Energia Especial obedece limite de 4 por nome.</td></tr>
</table>

""" + ver_tambem("regras.ataque_dano", "regras.recuo", "decks.regras_construcao", "glossario"),

        "infantil": """<h2>Energia 🔋</h2>

<h3>Para que serve?</h3>
<p>Energia é o que faz seus Pokémon atacarem! Cada ataque pede um
número e tipo de Energia específico.</p>

<h3>2 tipos de Energia</h3>

<h4>🌿 Energia Básica</h4>
<ul>
<li>São cartas simples, só dão energia.</li>
<li>9 tipos: Planta 🌿, Fogo 🔥, Água 💧, Elétrico ⚡, Psíquico 🔮,
Lutador 👊, Sombrio 🌑, Metal ⚙, Dragão 🐉.</li>
<li>✨ <b>Você pode ter quantas quiser no deck!</b></li>
</ul>

<h4>⭐ Energia Especial</h4>
<ul>
<li>São cartas com texto de bônus (cura, escudo, etc).</li>
<li>Funcionam como energia + bônus.</li>
<li>⚠ Segue a regra normal: <b>máximo 4 por nome no deck</b>.</li>
</ul>

<h3>Como usar</h3>
<ol>
<li>No seu turno, pegue 1 Energia da mão.</li>
<li>Cole em qualquer Pokémon seu (Ativo ou do Banco).</li>
<li>Quando o Pokémon tiver Energia suficiente, pode atacar!</li>
</ol>

<h3>⚠ Importante</h3>
<ul>
<li>Só <b>1 Energia por turno</b>! (a não ser que uma carta especial
deixe colocar mais)</li>
<li>Se o Pokémon for nocauteado, as Energias vão para o descarte
junto.</li>
</ul>"""
    },

    "regras.vencer": {
        "tipo": "conceitual",
        "tags": ["vitoria", "derrota", "premios"],
        "fontes": ["TPCi Rulebook 2024"],
        "titulo": "Como vencer",
        "icone": "",
        "adulto": """<h2>Como vencer a partida</h2>

<h3>Definição</h3>
<p>A partida termina quando uma das 3 condições de vitória é cumprida.
Não há limite de turnos para o término natural; em torneio oficial,
existe limite de tempo cronometrado (50 minutos + 3 turnos extras).</p>

<h3>Condições de vitória</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Condição</th><th>Descrição</th><th>Quem vence</th></tr>
<tr>
<td><b>Pegar todas as Cartas de Prêmio</b></td>
<td>Coletar as 6 (ou 4 ou 3) Cartas de Prêmio iniciais por nocautear Pokémon do oponente.</td>
<td>Jogador que coletou todos os prêmios.</td>
</tr>
<tr>
<td><b>Sem Pokémon em jogo</b></td>
<td>O oponente fica sem Pokémon Ativo nem no Banco após nocaute.</td>
<td>Jogador adversário.</td>
</tr>
<tr>
<td><b>Sem cartas no deck</b></td>
<td>O oponente é incapaz de comprar carta na sua fase de compra obrigatória (deck vazio).</td>
<td>Jogador adversário.</td>
</tr>
</table>

<h3>Concessão de prêmios por nocaute</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Tipo do Pokémon nocauteado</th><th>Prêmios concedidos</th></tr>
<tr><td>Pokémon comum (Básico, Fase 1, Fase 2 sem subtipo especial)</td><td>1</td></tr>
<tr><td>Pokémon ex / V / VSTAR / GX / EX (era anterior)</td><td>2</td></tr>
<tr><td>Pokémon VMAX</td><td>3</td></tr>
</table>

<h3>Tamanho de prêmios em formatos alternativos</h3>
<ul>
<li><b>Formato Padrão (60 cartas):</b> 6 prêmios.</li>
<li><b>Formato Reduzido (40 cartas, casual):</b> 4 prêmios.</li>
<li><b>Formato Iniciante (30 cartas):</b> 3 prêmios.</li>
</ul>

<h3>Casos especiais (KO simultâneo)</h3>
<p>Quando ambos jogadores nocauteiam Pokémon no mesmo evento (ex.: dano
de Confusão derrota Pokémon Ativo + ataque derrota oponente):</p>
<ol>
<li>Resolva o KO causado pelo jogador da vez primeiro.</li>
<li>Se o jogador da vez ganha a partida, ele vence (mesmo que o oponente
também tivesse condição cumprida).</li>
<li>Se ambos cumpriram condições simultaneamente e o jogador da vez não
venceu, recorra ao desempate da regra (era SV: vitória atribuída ao
jogador da vez se ambos cumpriram exatamente "Sem Pokémon em jogo").</li>
</ol>

<h3>Vitória por concessão</h3>
<p>Em torneio, qualquer jogador pode conceder a partida a qualquer
momento. Não há penalidade.</p>

""" + ver_tambem("regras.ataque_dano", "regras.fases", "regras.ativo_banco"),

        "infantil": """<h2>Como vencer! 🏆</h2>

<h3>3 jeitos de ganhar</h3>

<ol>
<li>🎁 <b>Pegar todos os prêmios</b><br>
Você começa com 6 cartas de prêmio. Cada vez que você nocauteia um
Pokémon do oponente, pega 1 prêmio. Se nocauteou um Pokémon especial
(ex, V, VMAX), pega 2 ou 3! Quando pegar todos = <b>VITÓRIA!</b> 🥇</li>

<li>👻 <b>O oponente fica sem Pokémon</b><br>
Se o oponente não tem mais nenhum Pokémon (nem Ativo nem no Banco),
você ganha automaticamente! 🎉</li>

<li>📭 <b>O oponente fica sem cartas</b><br>
Se o oponente precisa comprar uma carta mas o deck dele está vazio,
ele perde na hora! Você ganha! 🎊</li>
</ol>

<h3>Quantos prêmios cada Pokémon vale?</h3>
<ul>
<li>Pokémon comum = <b>1 prêmio</b> 🎁</li>
<li>Pokémon ex / V / VSTAR / GX = <b>2 prêmios</b> 🎁🎁</li>
<li>Pokémon VMAX = <b>3 prêmios</b> 🎁🎁🎁</li>
</ul>

<h3>💡 Estratégia</h3>
<p>Cuidado com Pokémon especiais — eles dão muitos prêmios para o
oponente se forem nocauteados! ⚠</p>"""
    },

    "decks": {
        "tipo": "conceitual",
        "tags": ["decks", "indice"],
        "fontes": [],
        "titulo": "Decks",
        "icone": "🗂",
        "adulto": """<h2>Decks — montagem e gerenciamento</h2>

<h3>Definição</h3>
<p>Um deck é um conjunto ordenado de cartas que o jogador usa numa
partida. O Pokémon TCG oficial requer 60 cartas exatamente. Esta
seção do aplicativo cobre todos os fluxos relacionados a decks.</p>

<h3>Estrutura desta seção</h3>
<ol>
<li><b>Lista de decks</b> — visão geral dos decks salvos.</li>
<li><b>Montador de decks</b> — interface principal de edição.</li>
<li><b>Regras de construção</b> — restrições oficiais validadas
automaticamente.</li>
<li><b>Tamanho-alvo personalizado</b> — formatos não-oficiais
(40, 30 cartas).</li>
<li><b>Sinergia</b> — sugestões automatizadas baseadas em
estatísticas competitivas.</li>
<li><b>Importar</b> — trazer decks de PTCGL ou Limitless TCG.</li>
<li><b>Exportar</b> — enviar para PTCGL (texto) ou PDF de inscrição.</li>
</ol>

<h3>Persistência</h3>
<p>Decks são salvos automaticamente no banco de dados local do
aplicativo. Sem necessidade de "Salvar" manual. A persistência é
imediata após cada modificação.</p>

""" + ver_tambem("decks.hub", "decks.deckbuilder", "decks.regras_construcao", "regras"),

        "infantil": """<h2>Decks 🗂</h2>

<h3>O que é deck?</h3>
<p>Um deck é o conjunto de 60 cartas que você usa para jogar! 🃏</p>

<h3>O que tem nesta área</h3>
<ul>
<li>📋 <b>Lista de decks</b> — todos os seus decks salvos</li>
<li>🛠 <b>Montador</b> — montar e editar deck</li>
<li>📐 <b>Regras</b> — o que pode e não pode num deck</li>
<li>🎯 <b>Tamanho personalizado</b> — para deck menor (treino)</li>
<li>🌟 <b>Sinergia</b> — sugestões de cartas que combinam</li>
<li>📥 <b>Importar</b> — trazer deck de outro lugar</li>
<li>📤 <b>Exportar</b> — gerar PDF ou texto para compartilhar</li>
</ul>

<h3>💡 Bom saber</h3>
<p>Tudo que você faz é salvo automaticamente! Não precisa apertar
"Salvar". 💾✨</p>"""
    },

    "configuracoes": {
        "tipo": "referencia",
        "tags": ["configuracoes", "preferencias"],
        "fontes": [],
        "titulo": "Configurações",
        "icone": "⚙",
        "adulto": """<h2>Configurações</h2>

<h3>Resumo</h3>
<p>A janela de Configurações concentra todas as preferências do
aplicativo. Acesso: menu <i>Arquivo → Configurações</i> ou atalho
correspondente. Está organizada em grupos temáticos.</p>

<h3>Grupos disponíveis</h3>

<h4>1. Fontes de dados públicas</h4>
<p>O aplicativo consulta dois bancos de dados públicos de cartas
Pokémon: <b>TCGdex</b> (primário) e <b>Scrydex</b> (alternativa).
Ambos são gratuitos e não requerem cadastro. Esta seção é apenas
informativa.</p>

<h4>2. Limitless TCG (chave opcional)</h4>
<p>O Limitless TCG é o principal site de torneios competitivos. Uma
chave de API liberada pelo site eleva o limite de consultas e habilita
acesso a decks de torneio. A chave é armazenada com criptografia
forte no computador local; o aplicativo nunca transmite a chave para
servidores externos exceto o próprio Limitless.</p>
<p>Sem a chave: o aplicativo opera com limite menor de consultas. As
funcionalidades principais permanecem disponíveis.</p>

<h4>3. Aparência</h4>
<p>3 modos de tema visual:</p>
<ul>
<li><b>Claro</b> — cores claras (fundo branco).</li>
<li><b>Escuro</b> — cores escuras (fundo grafite).</li>
<li><b>Automático</b> — segue a configuração do sistema operacional.</li>
</ul>
<p>A mudança aplica-se imediatamente sem reiniciar o aplicativo.</p>

<h4>4. Idioma (F31)</h4>
<p>7 opções de localização:</p>
<ul>
<li><b>Auto</b> — segue o idioma do sistema operacional (default no
primeiro uso).</li>
<li>Português (Brasil)</li>
<li>English (International)</li>
<li>日本語 (Japonês)</li>
<li>Deutsch (Alemão)</li>
<li>Français (Francês)</li>
<li>Español (Latinoamérica)</li>
<li>Español (España)</li>
</ul>
<p><b>A troca de idioma exige reinício do aplicativo.</b> Uma janela
pré-traduzida para o idioma escolhido confirma o reinício.</p>

<h4>5. Regulação Standard (F37)</h4>
<p>Define a marca de regulação atual e quantas marcas anteriores
permanecem válidas no formato Standard. Exemplos:</p>
<ul>
<li>Marca atual = "I", anteriores = 2 → janela válida: G, H, I.</li>
<li>Marca atual = "J", anteriores = 2 → janela válida: H, I, J.</li>
</ul>
<p>O cálculo é automático e propaga para o filtro de busca avançada
e para o validador de decks. Quando uma nova marca entra (ex.: "K"
em 2026), basta alterar este campo — todos os filtros se ajustam.</p>

<h3>Persistência</h3>
<p>Todas as configurações são salvas localmente. Não há nuvem.
Ao reinstalar o aplicativo, as preferências precisam ser reconfiguradas.</p>

<h3>Casos limite</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Se</th><th>Então</th></tr>
<tr><td>Idioma do sistema operacional não está suportado pelo aplicativo.</td><td>Auto resolve para "Español (Latinoamérica)" se sistema for família espanhol; caso contrário, Português (Brasil).</td></tr>
<tr><td>Chave Limitless inválida.</td><td>Mensagem de erro aparece ao tentar usar funcionalidade que requer a chave. Acesso público continua disponível.</td></tr>
<tr><td>Marca de regulação fora de A-Z.</td><td>O campo destaca em vermelho. O valor anterior permanece em uso.</td></tr>
</table>

""" + ver_tambem("atalhos", "creditos"),

        "infantil": """<h2>Configurações ⚙</h2>

<h3>O que dá pra mudar?</h3>

<h4>🎨 Aparência</h4>
<ul>
<li>☀ Claro</li>
<li>🌙 Escuro</li>
<li>🔄 Automático (segue seu computador)</li>
</ul>

<h4>🌐 Idioma</h4>
<p>Escolha o idioma do aplicativo entre 7 opções! Quando trocar, o
aplicativo precisa reiniciar — é rápido!</p>

<h4>🔑 Chave do Limitless TCG</h4>
<p>Se você tem uma chave especial do site Limitless, pode colocar
aqui para ter mais consultas. Não é obrigatório!</p>

<h4>📅 Rotação Standard</h4>
<p>Diz qual a marca atual de cartas válidas em torneio. Quando muda,
você atualiza aqui. 🔄</p>

<h3>💡 Dica</h3>
<p>Tudo é salvo no seu computador. Ninguém mais vê suas
configurações! 🔒</p>"""
    },

    "atalhos": {
        "tipo": "referencia",
        "tags": ["atalhos", "teclado", "shortcuts"],
        "fontes": [],
        "titulo": "Atalhos de teclado",
        "icone": "⌨",
        "adulto": """<h2>Atalhos de teclado</h2>

<h3>Resumo</h3>
<p>O aplicativo expõe atalhos de teclado para acelerar fluxos comuns.
A lista a seguir cobre os atalhos disponíveis na versão atual. Uma
auditoria completa e expansão estão programadas em F42.</p>

<h3>Atalhos globais</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Combinação</th><th>Ação</th></tr>
<tr><td><b>F1</b></td><td>Abrir esta janela de Ajuda.</td></tr>
<tr><td><b>F11</b></td><td>Alternar tela cheia.</td></tr>
<tr><td><b>Ctrl+Q</b></td><td>Sair do aplicativo.</td></tr>
<tr><td><b>Ctrl+W</b></td><td>Fechar a aba/tela atual e voltar à TelaInicial.</td></tr>
<tr><td><b>Esc</b></td><td>Fechar diálogo modal aberto.</td></tr>
</table>

<h3>Convenções de tooltips</h3>
<p>Botões da barra de ferramentas exibem o atalho associado entre
parênteses no tooltip ao passar o cursor. Exemplo:
<i>"Abrir Ajuda (F1)"</i>.</p>

<h3>Atalhos contextuais (dentro de diálogos)</h3>
<table border="1" cellpadding="6" cellspacing="0" style="border-collapse:collapse;width:100%;">
<tr style="background:#eff0f1;"><th>Diálogo</th><th>Combinação</th><th>Ação</th></tr>
<tr><td>Pesquisa</td><td>Enter</td><td>Submeter busca.</td></tr>
<tr><td>Configurações</td><td>Enter</td><td>Salvar e fechar.</td></tr>
<tr><td>Ajuda</td><td>Setas ↑↓</td><td>Navegar árvore.</td></tr>
</table>

<p><b>Expansão programada (F42):</b> Ctrl+B (busca), Ctrl+D (Deckbuilder),
Ctrl+L (lista de decks), Ctrl+I (importar), Ctrl+E (exportar),
Ctrl+, (Configurações), Ctrl+R (recarregar). Cada novo atalho passará
por aprovação prévia antes de implementação.</p>

""" + ver_tambem("configuracoes", "boas_vindas"),

        "infantil": """<h2>Atalhos de teclado ⌨</h2>

<h3>Para quê servem?</h3>
<p>Atalhos são teclas que fazem coisas rápido, sem precisar clicar
com o mouse! 🖱➡⌨</p>

<h3>Atalhos que você pode usar</h3>
<ul>
<li><b>F1</b> — Abrir esta ajuda 📖</li>
<li><b>F11</b> — Tela cheia 🖥</li>
<li><b>Ctrl+Q</b> — Sair do aplicativo 🚪</li>
<li><b>Ctrl+W</b> — Fechar aba atual ❌</li>
<li><b>Esc</b> — Fechar uma janelinha que abriu 🪟</li>
</ul>

<h3>💡 Dica</h3>
<p>Passe o mouse em cima dos botões da barra de cima — o aplicativo
mostra qual tecla é o atalho daquele botão! 🎯</p>

<p>Em breve: muitos novos atalhos para ficar ainda mais rápido! 🚀</p>"""
    },

    "creditos": {
        "tipo": "referencia",
        "tags": ["creditos", "tecnologias", "licenca"],
        "fontes": [],
        "titulo": "Créditos e licenças",
        "icone": "©",
        "adulto": """<h2>Créditos e licenças</h2>

<h3>Resumo</h3>
<p>O Pokémon TCG Viewer é um aplicativo de fãs para fãs, sem
afiliação oficial com a The Pokémon Company. Esta seção lista todas
as tecnologias, fontes de dados e contribuições que tornam o
aplicativo possível.</p>

<h3>Tecnologias e bibliotecas</h3>
<ul>
<li><b>Qt</b> — biblioteca multiplataforma para interface gráfica.
Site: qt.io</li>
<li><b>OpenSSL</b> — criptografia para armazenamento seguro de chaves
de API.</li>
<li><b>SQLite</b> — banco de dados local (decks, cache de cartas,
configurações).</li>
</ul>

<h3>Fontes de dados de cartas</h3>
<ul>
<li><b>pokemontcg.io</b> — API pública e gratuita com mais de 18.000
cartas Pokémon catalogadas. Mantida pela comunidade desde 2016.
Imagens originais provêm desta API.</li>
<li><b>Limitless TCG</b> — dados de torneios competitivos. Site:
play.limitlesstcg.com</li>
</ul>

<h3>Conteúdo Pokémon</h3>
<p>Pokémon e todas as marcas associadas (incluindo nomes de Pokémon,
nomes de ataques, ilustrações de cartas, mecânicas de jogo) pertencem
exclusivamente a:</p>
<ul>
<li><b>The Pokémon Company / Nintendo / Game Freak / Creatures Inc.</b></li>
</ul>
<p>Este aplicativo não é oficial e não tem afiliação com essas
empresas. Não é vendido. Toda a propriedade intelectual exibida
pertence aos respectivos titulares.</p>

<h3>Licença do aplicativo</h3>
<p>O código-fonte deste aplicativo é distribuído sob a:</p>
<p><b>PolyForm Noncommercial License 1.0.0</b></p>
<ul>
<li>✅ Uso pessoal permitido.</li>
<li>✅ Uso educacional permitido.</li>
<li>❌ Uso comercial proibido.</li>
<li>✅ Modificações permitidas (sob mesma licença).</li>
<li>✅ Redistribuição permitida (mantendo crédito).</li>
</ul>
<p>Texto completo da licença disponível no repositório
(arquivo LICENSE).</p>

<h3>Desenvolvimento</h3>
<p>Desenvolvido por <b>DragonDRV</b> (petrinhu@yahoo.com.br) com
auxílio do <b>Claude Code</b> (Anthropic) como par de programação.
Veja a janela <i>Sobre…</i> para informações detalhadas do processo
de construção e estimativa de tokens consumidos.</p>

<h3>Contato</h3>
<ul>
<li>📧 Email: petrinhu@yahoo.com.br</li>
<li>🐉 Repositório: codeberg.org/petrinhu/PokemonTCGViewer</li>
<li>📝 Reportes em pt-br ou en-INTL.</li>
</ul>

""" + ver_tambem("boas_vindas", "configuracoes"),

        "infantil": """<h2>Créditos e licenças ©</h2>

<h3>Quem fez?</h3>
<p>Este aplicativo foi feito por <b>DragonDRV</b> com a ajuda do
<b>Claude Code</b> (uma inteligência artificial)! 🤖</p>

<h3>Tecnologias usadas</h3>
<ul>
<li>🛠 <b>Qt</b> — para fazer a interface bonita</li>
<li>🔐 <b>OpenSSL</b> — para guardar suas chaves com segurança</li>
<li>💾 <b>SQLite</b> — para guardar seus decks no computador</li>
</ul>

<h3>De onde vêm as cartas?</h3>
<ul>
<li>🌐 <b>pokemontcg.io</b> — site público com mais de 18.000 cartas!</li>
<li>🏆 <b>Limitless TCG</b> — site de torneios oficiais</li>
</ul>

<h3>Pokémon ❤</h3>
<p>Todos os Pokémon, nomes de ataques e imagens das cartas pertencem
à <b>The Pokémon Company / Nintendo / Game Freak / Creatures Inc.</b></p>
<p>Este aplicativo é feito por fãs <b>para fãs</b>! Não é oficial e
não é vendido. 💝</p>

<h3>Posso usar?</h3>
<ul>
<li>✅ Pode usar em casa, de graça!</li>
<li>✅ Pode usar para estudar/aprender!</li>
<li>❌ Não pode vender!</li>
</ul>

<h3>Quer falar com o criador?</h3>
<ul>
<li>📧 petrinhu@yahoo.com.br</li>
<li>🐉 codeberg.org/petrinhu/PokemonTCGViewer</li>
</ul>"""
    },
}


# ===== Glossário (35º nó NOVO) =====

GLOSSARIO_ADULTO = """<h2>Glossário</h2>

<h3>Resumo</h3>
<p>Lista alfabética de termos canônicos do Pokémon TCG e do aplicativo.
Sempre que um termo aparece marcado em <i>itálico</i> ou negrito em
outro nó da Ajuda, sua definição completa está aqui.</p>

<h3>A</h3>
<dl>
<dt><b>ACE SPEC</b></dt>
<dd>Subtipo especial de carta Item. Limite estrito de 1 cópia por
deck (sobrepõe a regra geral de máximo 4). Reintroduzido em 2024
(expansão Paldean Fates). Cada nova expansão adiciona 1-2 ACE SPEC
novas. Selo dourado e texto "ACE SPEC" abaixo do nome identificam
visualmente.</dd>

<dt><b>Adormecido</b></dt>
<dd>Condição especial. Pokémon não ataca nem recua. Cura: jogar
moeda no início do próprio turno (cara → acorda).</dd>

<dt><b>Apoiador</b></dt>
<dd>Subtipo de Treinador. Limite estrito: 1 por turno. Não pode ser
jogado pelo jogador 1 no primeiro turno do jogo.</dd>

<dt><b>Ataque</b></dt>
<dd>Ação que o Pokémon Ativo executa contra o oponente, contanto que
os requisitos de Energia estejam pagos. Cada ataque lista custo em
símbolos de Energia, dano base e efeitos secundários.</dd>

<dt><b>Ativo</b> (Pokémon Ativo)</dt>
<dd>O único Pokémon em posição de combate. Recebe ataques diretos.
Cada jogador mantém exatamente 1 Pokémon Ativo durante a partida.</dd>
</dl>

<h3>B</h3>
<dl>
<dt><b>Banco</b></dt>
<dd>Zona de reserva onde ficam os Pokémon não-Ativos. Capacidade
máxima: 5 Pokémon.</dd>

<dt><b>Básico</b></dt>
<dd>Estágio inicial de um Pokémon. Único estágio jogável diretamente
da mão para o Banco ou Ativo.</dd>
</dl>

<h3>C</h3>
<dl>
<dt><b>Cache local</b></dt>
<dd>Banco de dados local do aplicativo que armazena cartas
visualizadas por 7 dias. Permite reaberturas instantâneas sem
internet.</dd>

<dt><b>Carta de Prêmio</b></dt>
<dd>1 das 6 (ou 4 ou 3) cartas separadas no início da partida.
Tomadas pelo jogador a cada nocaute do oponente.</dd>

<dt><b>Confuso</b></dt>
<dd>Condição especial. Ao atacar, joga-se moeda; coroa → o ataque
falha e o Pokémon recebe 30 de dano em si mesmo.</dd>
</dl>

<h3>D</h3>
<dl>
<dt><b>Deck</b></dt>
<dd>Conjunto de cartas usado em partida. Tamanho oficial: 60 cartas.
Tamanhos casuais suportados: 30 ou 40 cartas.</dd>

<dt><b>Deckbuilder</b></dt>
<dd>Tela do aplicativo onde se edita um deck (adicionar/remover
cartas, validar, exportar).</dd>
</dl>

<h3>E</h3>
<dl>
<dt><b>Energia Básica</b></dt>
<dd>Carta de Energia sem texto de efeito. 9 tipos elementais.
Ilimitada no deck.</dd>

<dt><b>Energia Especial</b></dt>
<dd>Carta de Energia com efeito adicional. Segue regra de máximo 4
cópias por nome canônico.</dd>

<dt><b>Energia Incolora</b> (símbolo ⭐)</dt>
<dd>Categoria neutra de Energia. Não existe carta de Energia Básica
Incolora — o símbolo ⭐ no custo de ataque é satisfeito por qualquer
tipo de Energia anexada (básica ou especial). Pokémon como Eevee,
Snorlax, Pidgey e Meowth pertencem à categoria Incolor no TCG.</dd>

<dt><b>Envenenado</b></dt>
<dd>Condição especial. Recebe 10 de dano por marcador de veneno
entre os turnos.</dd>

<dt><b>Estádio</b></dt>
<dd>Subtipo de Treinador. Permanece em jogo. Apenas 1 Estádio em
jogo por vez (substituição descarta o anterior).</dd>

<dt><b>Fada</b> (tipo descontinuado)</dt>
<dd>Tipo elemental introduzido em 2014 (era XY) e <b>descontinuado
em 2020</b> (era Sword &amp; Shield). Cartas Fada permanecem
jogáveis em formato Expandido. Pokémon antes Fada (Sylveon, Gardevoir,
Mr. Mime, Clefairy) foram reclassificados como Psíquico no Standard
atual.</dd>

<dt><b>Estendido</b></dt>
<dd>Formato competitivo que aceita marcas de regulação D em diante
(era Sword &amp; Shield). Maior pool de cartas que o Standard.</dd>

<dt><b>Evolução</b></dt>
<dd>Transformação de Pokémon Básico em Fase 1, ou Fase 1 em Fase 2.
Cura todas as condições especiais ao evoluir.</dd>

<dt><b>ex</b> (Pokémon ex)</dt>
<dd>Subtipo moderno (era SV) com letras minúsculas. Concede 2 Cartas
de Prêmio ao oponente quando nocauteado.</dd>
</dl>

<h3>F</h3>
<dl>
<dt><b>Fase 1 / Fase 2</b></dt>
<dd>Estágios evolutivos. Fase 1 evolui de Básico; Fase 2 evolui de
Fase 1.</dd>

<dt><b>Ferramenta Pokémon</b></dt>
<dd>Subtipo de Treinador. Anexa-se a um Pokémon (1 por Pokémon).
Permanece em jogo.</dd>

<dt><b>Formato</b></dt>
<dd>Conjunto de regras de torneio. Padrão: cartas atuais.
Estendido: cartas mais antigas. GLC: formato singleton com
restrições de tipo.</dd>

<dt><b>Fraqueza</b></dt>
<dd>Tipo elemental que multiplica o dano recebido pelo Pokémon
(era SV: ×2; eras anteriores: +20 ou +30 fixos).</dd>
</dl>

<h3>G - I</h3>
<dl>
<dt><b>HP</b> (Hit Points)</dt>
<dd>Pontos de vida do Pokémon. Quando dano acumulado iguala ou
excede HP, ocorre nocaute.</dd>

<dt><b>Incolor</b></dt>
<dd>Ver "Energia Incolora".</dd>

<dt><b>Item</b></dt>
<dd>Subtipo de Treinador. Sem limite por turno.</dd>
</dl>

<h3>L - M</h3>
<dl>
<dt><b>Limitless TCG</b></dt>
<dd>Site oficial de cobertura de torneios competitivos
(play.limitlesstcg.com). Fonte de dados de decks competitivos
usados pelo painel de Sinergia.</dd>

<dt><b>Mulligan</b></dt>
<dd>Procedimento de recompra ao não ter Pokémon Básico na mão
inicial. O oponente compra 1 carta extra por mulligan declarado.</dd>
</dl>

<h3>N - P</h3>
<dl>
<dt><b>Nocaute</b> (KO)</dt>
<dd>Estado em que o dano acumulado iguala ou excede o HP do
Pokémon. Pokémon nocauteado vai para o descarte com tudo anexado.
Concede prêmios ao oponente.</dd>


<dt><b>Padrão</b></dt>
<dd>Formato competitivo principal. Aceita apenas cartas com marca
de regulação atual (a partir de abril 2025: G, H, I).</dd>

<dt><b>Paralisado</b></dt>
<dd>Condição especial. Pokémon não ataca nem recua. Cura
automaticamente no fim do próximo turno do oponente.</dd>

<dt><b>Pivô (de Sinergia)</b></dt>
<dd>Carta marcada com checkbox no Deckbuilder para análise de
sinergia. Limite de 3 pivôs por consulta.</dd>

<dt><b>PTCGL</b> (Pokémon TCG Live)</dt>
<dd>Aplicativo oficial da The Pokémon Company para jogo online.
Formato de exportação de deck reconhecido pelo aplicativo.</dd>
</dl>

<h3>Q - R</h3>
<dl>
<dt><b>Queimado</b></dt>
<dd>Condição especial. Joga moeda entre turnos; coroa → 20 de
dano. Cara → cura.</dd>

<dt><b>Rare Candy</b></dt>
<dd>Carta Item que permite pular Fase 1 e evoluir Básico
diretamente para Fase 2.</dd>

<dt><b>Recuo</b></dt>
<dd>Ação voluntária de trocar o Pokémon Ativo por um do Banco.
Custo de Energia indicado no canto inferior direito da carta.
Cura todas as condições especiais.</dd>

<dt><b>Marca de Regulação</b></dt>
<dd>Letra de A a Z impressa em cartas modernas (Sword &amp; Shield
em diante). Identifica em qual era a carta foi lançada e em quais
formatos é válida.</dd>

<dt><b>Resistência</b></dt>
<dd>Tipo elemental que reduz o dano recebido pelo Pokémon (era SV:
-30; eras anteriores: -20 ou -30 fixos).</dd>
</dl>

<h3>S - V</h3>
<dl>
<dt><b>Sinergia</b></dt>
<dd>Pontuação calculada pelo aplicativo que mede como uma carta
combina com seus pivôs, baseada em frequência em decks
competitivos.</dd>

<dt><b>Standard</b></dt>
<dd>Ver Padrão.</dd>

<dt><b>Treinador</b></dt>
<dd>Categoria de carta que representa ações estratégicas. Subdivide-se
em Item, Apoiador, Estádio, Ferramenta Pokémon e ACE SPEC.</dd>

<dt><b>V</b> (Pokémon V)</dt>
<dd>Subtipo da era Sword &amp; Shield. Sempre Básico. Concede 2
Cartas de Prêmio quando nocauteado.</dd>

<dt><b>VMAX</b></dt>
<dd>Evolução de Pokémon V. Concede 3 Cartas de Prêmio quando
nocauteado.</dd>

<dt><b>VSTAR</b></dt>
<dd>Evolução alternativa de Pokémon V. Concede 2 Cartas de Prêmio +
ataque/habilidade VSTAR exclusiva (1 vez por jogo).</dd>
</dl>
"""

GLOSSARIO_INFANTIL = """<h2>Glossário 📚</h2>

<p>Significado das palavrinhas difíceis que aparecem nas cartas e
neste aplicativo!</p>

<h3>A - B</h3>
<ul>
<li><b>ACE SPEC ⭐</b>: carta especial. Só pode 1 no deck inteiro!</li>
<li><b>Adormecido 💤</b>: o Pokémon dorme. Não pode atacar.</li>
<li><b>Apoiador 👤</b>: tipo de Treinador. Só 1 por turno!</li>
<li><b>Ataque ⚔</b>: o golpe que o Pokémon dá no oponente.</li>
<li><b>Ativo 💪</b>: o Pokémon que está lutando agora.</li>
<li><b>Banco 🪑</b>: até 5 Pokémon esperando a vez deles.</li>
<li><b>Básico 🥚</b>: o primeiro estágio do Pokémon.</li>
</ul>

<h3>C - E</h3>
<ul>
<li><b>Carta de Prêmio 🎁</b>: 6 cartas separadas no começo. Você
pega 1 cada vez que nocauteia um Pokémon!</li>
<li><b>Confuso ❓</b>: pode atacar errado e se machucar!</li>
<li><b>Deck 🃏</b>: as 60 cartas que você usa para jogar.</li>
<li><b>Energia 🔋</b>: o que faz os ataques funcionarem.</li>
<li><b>Envenenado ☠</b>: o Pokémon toma dano entre turnos.</li>
<li><b>Estádio 🏟</b>: tipo de carta de Treinador que fica na
mesa.</li>
<li><b>Estendido 📜</b>: formato com cartas mais antigas.</li>
<li><b>Evolução 🌱➡🌳</b>: o Pokémon ficar mais forte!</li>
<li><b>ex ✨</b>: Pokémon especial e poderoso (era SV).</li>
</ul>

<h3>F - I</h3>
<ul>
<li><b>Fase 1 / Fase 2 🐾👑</b>: os outros estágios da evolução.</li>
<li><b>Ferramenta 🧰</b>: cola num Pokémon para dar bônus.</li>
<li><b>Fraqueza 💔</b>: tipo que faz mais dano em você.</li>
<li><b>HP ❤</b>: pontos de vida do Pokémon.</li>
<li><b>Item 📦</b>: tipo de Treinador. Pode jogar quantos quiser!</li>
</ul>

<h3>L - P</h3>
<ul>
<li><b>Mulligan 🔄</b>: quando não vem Pokémon Básico na mão e
você troca.</li>
<li><b>Nocaute 💥</b>: quando o Pokémon "morre" no jogo.</li>
<li><b>Padrão (Standard) ⭐</b>: formato com cartas mais novas.</li>
<li><b>Paralisado ⚡</b>: o Pokémon trava!</li>
</ul>

<h3>Q - V</h3>
<ul>
<li><b>Queimado 🔥</b>: o Pokémon toma dano entre turnos.</li>
<li><b>Rare Candy 🍬</b>: pula Fase 1 e evolui direto pra Fase 2!</li>
<li><b>Recuo 🔄</b>: trocar o Pokémon Ativo por um do Banco.</li>
<li><b>Sinergia 🌟</b>: cartas que combinam bem juntas.</li>
<li><b>Treinador 🎓</b>: cartas que não são Pokémon nem Energia.</li>
<li><b>V / VMAX / VSTAR ⭐</b>: tipos de Pokémon especiais.</li>
</ul>

<p>💡 Sempre que você ver uma palavra que não entende, volte aqui!</p>
"""


def img_tipo(arquivo):
    return (f'<img src="qrc:/tipos/{arquivo}.png" width="16" '
            f'height="16" style="vertical-align:middle;" />')

# Substituições "emoji + nome do tipo" → "img + nome". Aplicado a todos
# os campos adulto/infantil pós-aplicação. Apenas para os 9 tipos com
# PNG disponível. Metal (⚙) e Fada (🧚) mantêm emoji por falta de PNG.
SUBS_TIPO = [
    ("🌿 Planta",     img_tipo("Grass") + " Planta"),
    ("🔥 Fogo",       img_tipo("Fire") + " Fogo"),
    ("💧 Água",       img_tipo("Water") + " Água"),
    ("⚡ Elétrico",   img_tipo("Lightning") + " Elétrico"),
    ("🔮 Psíquico",   img_tipo("Psychic") + " Psíquico"),
    ("👊 Lutador",    img_tipo("Fighting") + " Lutador"),
    ("🌑 Sombrio",    img_tipo("Darkness") + " Sombrio"),
    ("🐉 Dragão",     img_tipo("Dragon") + " Dragão"),
    ("⭐ Incolor",    img_tipo("Colorless") + " Incolor"),
    ("🛡 Metal",      img_tipo("Metal") + " Metal"),
    ("🧚 Fada",       img_tipo("Fairy") + " Fada"),
]


def aplicar_subs_tipos(html):
    if not html: return html
    for emoji_nome, tag_nome in SUBS_TIPO:
        html = html.replace(emoji_nome, tag_nome)
    return html


def main():
    d = json.load(open(SRC, encoding="utf-8"))

    # Atualizar nós existentes
    for n in d["nos"]:
        if n["id"] in CONTEUDO:
            c = CONTEUDO[n["id"]]
            n["titulo"] = c["titulo"]
            if c.get("icone"): n["icone"] = c["icone"]
            n["adulto"] = c["adulto"]
            n["infantil"] = c["infantil"]
            # Metadados RAG
            n["tipo"] = c["tipo"]
            n["tags"] = c["tags"]
            n["fontes"] = c["fontes"]
            n["atualizado_em"] = ATUALIZADO

    # Adicionar nó "glossario" (35º) — se ainda não existe
    if not any(n["id"] == "glossario" for n in d["nos"]):
        d["nos"].append({
            "id": "glossario",
            "titulo": "Glossário",
            "icone": "📚",
            "adulto": GLOSSARIO_ADULTO,
            "infantil": GLOSSARIO_INFANTIL,
            "tipo": "referencia",
            "tags": ["glossario", "termos", "referencia"],
            "fontes": ["bulbapedia", "TPCi Rulebook 2024"],
            "atualizado_em": ATUALIZADO,
        })

    # Adicionar/atualizar apêndices (3 nós novos: Fada, tipos duplos,
    # histórico de regras). Aparecem como filhos de regras/glossario na árvore.
    for apend_id, apend_dados in apendices_dict().items():
        existente = next((n for n in d["nos"] if n["id"] == apend_id), None)
        if existente:
            existente.update({
                "titulo": apend_dados["titulo"],
                "icone": apend_dados["icone"],
                "adulto": apend_dados["adulto"],
                "infantil": apend_dados["infantil"],
                "tipo": apend_dados["tipo"],
                "tags": apend_dados["tags"],
                "fontes": apend_dados["fontes"],
                "atualizado_em": ATUALIZADO,
            })
        else:
            d["nos"].append({
                "id": apend_id,
                "titulo": apend_dados["titulo"],
                "icone": apend_dados["icone"],
                "adulto": apend_dados["adulto"],
                "infantil": apend_dados["infantil"],
                "tipo": apend_dados["tipo"],
                "tags": apend_dados["tags"],
                "fontes": apend_dados["fontes"],
                "atualizado_em": ATUALIZADO,
            })

    # Substituir emojis de tipos por imagens PNG (em todos os nós)
    for n in d["nos"]:
        n["adulto"] = aplicar_subs_tipos(n.get("adulto", ""))
        n["infantil"] = aplicar_subs_tipos(n.get("infantil", ""))

    with open(SRC, "w", encoding="utf-8") as f:
        json.dump(d, f, ensure_ascii=False, indent=4)

    total = len(d["nos"])
    atualizados = sum(1 for n in d["nos"] if n.get("atualizado_em") == ATUALIZADO)
    print(f"OK — {total} nós no master, {atualizados} marcados com atualizado_em={ATUALIZADO}")


if __name__ == "__main__":
    main()
