# Auditoria F31 — strings hardcoded sem tr()

Gerado em: 2026-04-26T10:01:40-03:00

Critério: literais `"..."` com letras (incluindo acentuadas) que NÃO
estão envoltos em `tr()`, `QStringLiteral()`, `setObjectName()`,
`QString::fromUtf8()`, ou em linhas de `#include` ou `qDebug()`.

## src/apresentacao/dialogos/dialogo_configuracoes.cpp
```
72:        QString("color: %1; font-size: 12px;").arg(tema::subTexto()));
90:        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
102:        QString("color: %1; font-size: 11px;").arg(tema::subTexto()));
159:        QString("color: %1; background: transparent;").arg(tema::positivo()));
260:            QString("color: %1; font-size: 12px;").arg(tema::positivo()));
288:                QString("color: %1; font-size: 12px;").arg(tema::positivo()));
307:            QString("color: %1; font-size: 12px;").arg(tema::subTexto()));
```

## src/apresentacao/janelas/janela_principal.cpp
```
130:    setWindowTitle("PokemonTCGViewer");
496:            "color: palette(mid); font-weight: bold; font-size: 10px; padding: 0 4px;"));
911:        "test-driven-development, finishing-a-development-branch, using-git-worktrees, "
```

## src/apresentacao/tema/tema.cpp
```
118:               "recurso ausente ou .qrc nao registrado.");
```

## src/apresentacao/widgets/aba_carta.cpp
```
56:    m_lbl_status->setText("Carregando dados da carta...");
92:        QString("color: %1; font-size: 12px;")
113:                m_painel_detalhe->exibirErro("Erro ao carregar detalhes: " + erro);
114:                mostrarStatus("Erro ao carregar dados: " + erro, true);
152:                m_painel_resultados->exibirErro("Erro ao buscar resultados: " + erro);
156:                     << "resultados competitivos";
175:        QMessageBox::warning(this, "Deck nao encontrado",
183:        QMessageBox::warning(this, "Limite atingido",
185:                    "mecanicas ex/V/VMAX/VSTAR/GX).")
192:    QMessageBox::information(this, "Adicionada",
```

## src/apresentacao/widgets/aba_deckbuilder.cpp
```
63:    else { m_deck.id = m_deck_id; m_deck.nome = "Deck novo";
159:    m_campo_jogador->setPlaceholderText("Jogador");
169:    m_btn_exportar->setText("Exportar");
176:    m_act_copiar_ptcgl = menu_exportar->addAction("Copiar PTCGL");
180:        QMessageBox::information(this, "Exportado",
192:    m_btn_deletar = new QPushButton("Deletar deck", this);
196:        const auto resp = QMessageBox::question(this, "Deletar deck",
216:                        "Confirma o uso de %1 carta(s) como alvo deste deck?").arg(novo_valor),
282:                QString("Limite de %1 cartas atingido").arg(m_deck.tamanho_alvo),
284:                        "Adicionar mesmo assim?").arg(total).arg(m_deck.tamanho_alvo),
346:            const bool basica = (resolvida.supertipo == "Energy"
416:        : QString("alvo de %1").arg(alvo);
505:        this, "Salvar deck em PDF", default_path, "PDF (*.pdf)");
```

## src/apresentacao/widgets/aba_decks.cpp
```
30:        out << QString("Limite de 4 cartas por nome violado: %1")
71:    m_btn_importar = new QPushButton("Importar texto", this);
72:    m_btn_deletar  = new QPushButton("Deletar", this);
150:    d.nome          = "Deck novo";
161:        this, "Importar deck", "Cole texto PTCGL ou URL/ID do Limitless:", "", &ok);
170:                    QMessageBox::warning(this, "Erro de import",
171:                        QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
189:        QMessageBox::warning(this, "Erro de import",
190:            QString("Linha %1: %2").arg(erro->linha).arg(erro->mensagem));
210:    auto* aDuplicar = menu.addAction("Duplicar");
211:    auto* aExportar = menu.addAction("Exportar");
213:    auto* aDeletar  = menu.addAction("Deletar");
237:    const auto resp = QMessageBox::question(this, "Deletar deck",
262:    QMessageBox::information(this, "Exportado",
```

## src/apresentacao/widgets/aba_pesquisa.cpp
```
35:        "Digite ao menos 3 caracteres do nome (busca por substring) e "
36:        "pressione Enter ou clique em Buscar");
39:    m_btn_buscar = new QPushButton("Buscar", this);
43:    m_btn_buscar->setToolTip("Buscar cartas pelo nome digitado");
47:    m_btn_stop = new QPushButton("Stop", this);
86:    m_filtro_mega   = criarChip("Mega");
88:    m_filtro_v      = criarChip("V / VMAX");
89:    m_filtro_single = criarChip("Single Prizer");
92:    m_filtro_mega  ->setToolTip("Filtrar cartas Mega");
93:    m_filtro_gx    ->setToolTip("Filtrar cartas GX");
94:    m_filtro_v     ->setToolTip("Filtrar cartas V, VMAX e VSTAR");
171:                      || subs.contains("Mega", Qt::CaseInsensitive))) {
181:                   || subs.contains("VMAX", Qt::CaseInsensitive))) {
206:        QString("color: %1; font-size: 12px;")
229:        mostrarStatus("Digite pelo menos 3 caracteres.", true);
236:    m_grid->mostrarCarregando("Buscando cartas...");
252:                self->mostrarStatus("Erro: " + erro, true);
259:                self->mostrarStatus("Nenhuma carta encontrada.", false);
279:    mostrarStatus("Busca cancelada.", false);
```

## src/apresentacao/widgets/aba_vgc.cpp
```
59:           "tempo por turno, formato Best-of-3 das fases finais.")));
64:           "e IVs (Individual Values), escolha de Naturezas, Habilidades e Itens, "
77:           "Smogon Damage Calculator, lista de torneios e resultados, ranking de meta.")));
```

## src/apresentacao/widgets/dialogo_escolher_deck.cpp
```
23:    setWindowTitle("Escolher deck");
37:    auto* lbl = new QLabel("Ou selecione um deck existente:", this);
77:        this, "Novo deck", "Nome do deck:", QLineEdit::Normal, {}, &ok);
104:            "Selecione um deck ou crie um novo antes de confirmar.");
```

## src/apresentacao/widgets/grid_cartas.cpp
```
109:        m_overlay->property("stack_ptr").value<void*>());
121:        m_overlay->property("stack_ptr").value<void*>());
194:        label->setAccessibleName(carta.nome.isEmpty() ? "Carta sem nome" : carta.nome);
291:                 << "(" << dados.size() << "bytes)";
```

## src/apresentacao/widgets/grid_cartas.h
```
33:    void mostrarCarregando(const QString& mensagem = "Buscando cartas...");
```

## src/apresentacao/widgets/painel_busca_cartas.cpp
```
29:    m_campo->setPlaceholderText("Buscar carta por nome...");
32:    m_btn = new QPushButton("Buscar", this);
```

## src/apresentacao/widgets/painel_detalhe_carta.cpp
```
29:    return "data:image/png;base64," + QString::fromLatin1(ba.toBase64());
92:    m_titulo->setText("Carregando...");
103:    m_titulo->setText("Erro");
133:    linha("Subtipo",  carta.subtipos.join(", "));
134:    linha("Raridade", carta.raridade);
136:    linha("Artista",  carta.artista);
145:        linha("Fraqueza", fq.join(", "));
168:        (h.tipo.contains("VSTAR", Qt::CaseInsensitive) ? habVstar : habNormais).append(h);
173:                                        : h.tipo.toUpper().replace("POKE-", "POKÉ ");
291:        m_imagem->setText("Sem imagem");
308:    m_imagem->setText("Carregando...");
343:                 << "(" << dados.size() << "bytes)";
383:    dlg->setToolTip("Clique para fechar");
```

## src/apresentacao/widgets/painel_lista_deck.cpp
```
17:    QFont f("Monospace");
98:    if (!e.isEmpty()) { adicionarSecao("Energy",  totE); despejar(e); }
```

## src/apresentacao/widgets/painel_resultados_torneios.cpp
```
23:    auto* lblTitulo = new QLabel("Resultados em Torneios  (Limitless TCG):", this);
29:        {"Torneio", "Data", "Colocação", "Deck", "Jogador"});
49:    auto* item = new QTableWidgetItem("Buscando resultados...");
78:            r.data.isValid() ? r.data.toString("yyyy-MM-dd") : QString()));
91:        exibirErro("Nenhum resultado competitivo encontrado para esta carta.");
```

## src/apresentacao/widgets/painel_sinergia.cpp
```
89:    m_lbl_pivots->setText(QString("Pivots: %1/3 marcados").arg(m_pivots.size()));
```

## src/apresentacao/widgets/popover_carta.cpp
```
78:    if (url.isEmpty()) { m_imagem->setText("Sem imagem"); return; }
94:            self->m_imagem->setText("Erro");
100:            self->m_imagem->setText("Erro");
```

## src/apresentacao/widgets/strip_cartas_deck.cpp
```
29:            "background:%1; color:white; border-radius:11px;"
```

## src/apresentacao/widgets/tela_inicial.cpp
```
33:    m_campo->setPlaceholderText("Pesquisar carta por nome...");
38:    auto* btn = new QPushButton("Buscar", m_container_busca);
```

---

**Total: 108 candidatos em 19 arquivos**
