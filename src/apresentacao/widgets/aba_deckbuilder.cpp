#include "aba_deckbuilder.h"
#include "painel_busca_cartas.h"
#include "painel_lista_deck.h"
#include "painel_sinergia.h"
#include "strip_cartas_deck.h"
#include "popover_carta.h"

#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/menu_animavel.h"
#include "apresentacao/animacoes/animacao_hover.h"

#include "dominio/entidades/normalizador_nome_canonico.h"
#include "dominio/entidades/normalizador_subtipo_trainer.h"
#include "dominio/entidades/regulamentos.h"
#include "servico/servico_deckbuilder.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextDocument>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QDateTime>
#include <QCursor>
#include <QGuiApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QPointer>
#include <QMenu>
#include <QAction>

namespace apresentacao {

AbaDeckbuilder::AbaDeckbuilder(
    const QString& deck_id,
    std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
    std::shared_ptr<dominio::IServicoDeckbuilder> servico,
    std::shared_ptr<dominio::IRepositorioCartas> repo_cartas,
    std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
    std::shared_ptr<dominio::IServicoConsultaCartas> servico_consulta,
    std::shared_ptr<dominio::IServicoSinergia> servico_sinergia,
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent)
    , m_deck_id(deck_id)
    , m_repo_decks(std::move(repo_decks))
    , m_servico(std::move(servico))
    , m_repo_cartas(std::move(repo_cartas))
    , m_serializador(std::move(serializador))
    , m_servico_consulta(std::move(servico_consulta))
    , m_servico_sinergia(std::move(servico_sinergia))
    , m_cliente(cliente)
    , m_cache(cache)
{
    if (auto d = m_repo_decks->buscar(m_deck_id); d.has_value()) m_deck = *d;
    else { m_deck.id = m_deck_id; m_deck.nome = "Deck novo";
           m_deck.criado_em = m_deck.atualizado_em = QDateTime::currentMSecsSinceEpoch(); }

    m_timer_save = new QTimer(this);
    m_timer_save->setSingleShot(true);
    m_timer_save->setInterval(500);
    connect(m_timer_save, &QTimer::timeout, this, &AbaDeckbuilder::salvar);

    configurarLayout();
    rerenderizar();
    prefetchCartasDoDeck();
}

QString AbaDeckbuilder::nomeDeck() const { return m_deck.nome; }

void AbaDeckbuilder::prefetchCartasDoDeck()
{
    QPointer<AbaDeckbuilder> self(this);
    for (const auto& it : m_deck.itens) {
        const QString chave = it.set_ptcgo + "-" + it.numero;
        if (m_cartas_resolvidas.contains(chave)) continue;

        // Tenta hit no cache global (SQLite) antes de disparar busca async.
        if (auto hit = m_cache.recuperarCartaPorSetNum(it.set_ptcgo, it.numero);
            hit.has_value())
        {
            // Garante que carta_id_api do snapshot casa com o id da carta.
            if (hit->id.isEmpty()) hit->id = it.carta_id_api;
            m_cartas_resolvidas.insert(chave, *hit);
            continue;
        }

        const QString consulta = QString("set.ptcgoCode:%1 number:%2")
            .arg(it.set_ptcgo, it.numero);
        m_repo_cartas->buscarCartas(consulta, 1, 1,
            [self, chave](QVector<dominio::CartaPokemon> cartas, QString) {
                if (!self || cartas.isEmpty()) return;
                self->m_cartas_resolvidas.insert(chave, cartas.first());
            });
    }
}

void AbaDeckbuilder::abrirPopoverParaItem(const dominio::DeckItem& item)
{
    const QString chave = item.set_ptcgo + "-" + item.numero;
    auto exibir = [this, snapshot = item](dominio::CartaPokemon c) {
        // Sobrescreve o id da API pelo carta_id_api do snapshot pra o
        // ServicoDeckbuilder achar o item correto em adicionar/remover.
        c.id = snapshot.carta_id_api;
        m_popover->definirCarta(c, snapshot.quantidade, snapshot.subtipo_basic);
        m_popover->move(QCursor::pos());
        m_popover->show();
    };

    if (auto it = m_cartas_resolvidas.find(chave); it != m_cartas_resolvidas.end()) {
        exibir(*it);
        return;
    }

    // Cache miss em memoria: tenta cache global (SQLite) antes de async.
    if (auto hit = m_cache.recuperarCartaPorSetNum(item.set_ptcgo, item.numero);
        hit.has_value())
    {
        if (hit->id.isEmpty()) hit->id = item.carta_id_api;
        m_cartas_resolvidas.insert(chave, *hit);
        exibir(*hit);
        return;
    }

    // Cache miss total: busca async, depois exibe.
    QPointer<AbaDeckbuilder> self(this);
    const QString consulta = QString("set.ptcgoCode:%1 number:%2")
        .arg(item.set_ptcgo, item.numero);
    m_repo_cartas->buscarCartas(consulta, 1, 1,
        [self, chave, exibir](QVector<dominio::CartaPokemon> cartas, QString) {
            if (!self || cartas.isEmpty()) return;
            self->m_cartas_resolvidas.insert(chave, cartas.first());
            exibir(cartas.first());
        });
}

void AbaDeckbuilder::configurarLayout() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* header = new QHBoxLayout();
    m_campo_nome = new QLineEdit(m_deck.nome, this);
    m_campo_nome->setObjectName("campoNomeDeck");
    m_campo_nome->setStyleSheet("font-weight:bold; font-size:14px");
    connect(m_campo_nome, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_deck.nome = t;
        agendarSave();
        emit nomeAlterado(t);
    });
    m_campo_jogador = new QLineEdit(m_deck.jogador, this);
    m_campo_jogador->setObjectName("campoJogadorDeck");
    m_campo_jogador->setPlaceholderText(tr("Jogador"));
    m_campo_jogador->setMaximumWidth(160);
    connect(m_campo_jogador, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_deck.jogador = t;
        agendarSave();
    });
    m_lbl_validade = new QLabel(this);
    m_lbl_validade->setObjectName("labelValidade");
    m_btn_exportar = new QToolButton(this);
    m_btn_exportar->setObjectName("primary");
    m_btn_exportar->setText(tr("Exportar"));
    m_btn_exportar->setPopupMode(QToolButton::InstantPopup);
    m_btn_exportar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    apresentacao::animacoes::aplicarHoverAnim(m_btn_exportar);

    auto* menu_exportar = new apresentacao::animacoes::MenuAnimavel(m_btn_exportar);

    m_act_copiar_ptcgl = menu_exportar->addAction(tr("Copiar PTCGL"));
    connect(m_act_copiar_ptcgl, &QAction::triggered, this, [this]() {
        const QString texto = m_serializador->emitir(m_deck);
        QGuiApplication::clipboard()->setText(texto);
        QMessageBox::information(this, "Exportado",
            "Lista do deck copiada para a área de transferência.");
    });

    m_act_salvar_pdf = menu_exportar->addAction(tr("Salvar PDF…"));
    connect(m_act_salvar_pdf, &QAction::triggered, this, [this]() {
        salvarDeckEmPdf();
    });

    m_btn_exportar->setMenu(menu_exportar);
    m_act_salvar_pdf->setEnabled(!m_deck.itens.isEmpty());

    m_btn_deletar = new QPushButton(tr("Deletar deck"), this);
    m_btn_deletar->setObjectName("danger");
    apresentacao::animacoes::aplicarHoverAnim(m_btn_deletar);
    connect(m_btn_deletar, &QPushButton::clicked, this, [this]() {
        const auto resp = QMessageBox::question(this, "Deletar deck",
            QString("Tem certeza que quer deletar o deck \"%1\"? "
                    "Esta ação não pode ser desfeita.").arg(m_deck.nome),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (resp != QMessageBox::Yes) return;
        simularClicarBotaoDeletar();
    });

    // F38: botão [Deletar selecionadas] — remove em lote os itens marcados
    // na 2ª coluna de checkbox da lista lateral. Inicia desabilitado e
    // habilita sob demanda quando há >=1 seleção.
    m_btn_deletar_selecionadas = new QPushButton(tr("Deletar selecionadas"), this);
    m_btn_deletar_selecionadas->setObjectName("deletarSelecionadas");
    m_btn_deletar_selecionadas->setEnabled(false);
    // F42 B2: Ctrl+Del para acelerar a deleção em lote (Del puro fica
    // reservado para gestos contextuais futuros).
    m_btn_deletar_selecionadas->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Delete));
    m_btn_deletar_selecionadas->setToolTip(
        tr("Remove em lote as cartas marcadas na coluna de seleção — Ctrl+Del"));
    apresentacao::animacoes::aplicarHoverAnim(m_btn_deletar_selecionadas);
    connect(m_btn_deletar_selecionadas, &QPushButton::clicked, this, [this]() {
        const QStringList ids = m_painel_lista->selecao();
        if (ids.isEmpty()) return;

        // Constrói a lista de cartas alvo para mostrar na confirmação.
        QStringList linhas;
        int total = 0;
        for (const auto& it : m_deck.itens) {
            if (!ids.contains(it.carta_id_api)) continue;
            linhas << QString("• %1× %2").arg(it.quantidade).arg(it.nome);
            total += it.quantidade;
        }
        const auto resp = QMessageBox::question(this,
            tr("Deletar cartas selecionadas"),
            tr("Remover %1 carta(s) total das %2 linhas marcadas?\n\n%3")
                .arg(total).arg(ids.size())
                .arg(linhas.join(QStringLiteral("\n"))),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (resp != QMessageBox::Yes) return;

        simularConfirmarDeletarSelecionadas(true);
    });

    m_spin_tamanho = new QSpinBox(this);
    m_spin_tamanho->setObjectName("spinTamanhoAlvo");
    m_spin_tamanho->setRange(1, 250);
    m_spin_tamanho->setValue(m_deck.tamanho_alvo);
    m_spin_tamanho->setToolTip(tr("Tamanho-alvo do deck (padrão oficial: 60)"));
    connect(m_spin_tamanho, &QSpinBox::valueChanged, this, [this](int novo_valor) {
        if (novo_valor == m_deck.tamanho_alvo) return;
        if (novo_valor != 60) {
            const int anterior = m_deck.tamanho_alvo;
            const auto resp = QMessageBox::question(this,
                QStringLiteral("Confirmar tamanho"),
                QString("Decks oficiais sempre têm 60 cartas. "
                        "Confirma o uso de %1 carta(s) como alvo deste deck?").arg(novo_valor),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (resp != QMessageBox::Yes) {
                // Reverter o spin sem reentrar no slot
                const QSignalBlocker blocker(m_spin_tamanho);
                m_spin_tamanho->setValue(anterior);
                return;
            }
        }
        m_deck.tamanho_alvo = novo_valor;
        agendarSave();
        rerenderizar();
    });

    m_btn_toggle_sinergia = new QPushButton(tr("Sinergia ▶"), this);
    connect(m_btn_toggle_sinergia, &QPushButton::clicked, this, [this]() {
        const bool visivel = !m_painel_sinergia->isVisible();
        m_painel_sinergia->setVisible(visivel);
        m_btn_toggle_sinergia->setText(visivel ? "Sinergia ▼" : "Sinergia ▶");
    });

    header->addWidget(m_campo_nome);
    header->addWidget(m_campo_jogador);
    header->addWidget(m_lbl_validade);
    header->addStretch();
    header->addWidget(m_spin_tamanho);
    header->addWidget(m_btn_exportar);
    header->addWidget(m_btn_deletar_selecionadas);
    header->addWidget(m_btn_deletar);
    header->addWidget(m_btn_toggle_sinergia);
    root->addLayout(header);

    // Coluna central: lista de deck + strip horizontal
    auto* deckWidget = new QWidget(this);
    auto* deckCol = new QVBoxLayout(deckWidget);
    deckCol->setContentsMargins(0, 0, 0, 0);
    m_painel_lista = new PainelListaDeck(deckWidget);
    m_strip = new StripCartasDeck(*m_repo_cartas, m_cliente, m_cache, deckWidget);
    deckCol->addWidget(m_painel_lista, 1);
    deckCol->addWidget(m_strip, 0);

    m_painel_busca = new PainelBuscaCartas(m_servico_consulta, m_cliente, m_cache, this);
    m_painel_sinergia = new PainelSinergia(m_servico_sinergia, this);
    m_painel_sinergia->setVisible(false);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(m_painel_busca);
    splitter->addWidget(deckWidget);
    splitter->addWidget(m_painel_sinergia);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 1);
    root->addWidget(splitter);

    // Sincronizar pivots ao carregar deck inicial
    m_painel_sinergia->setPivots(m_deck.pivots);
    m_painel_lista->setPivots(m_deck.pivots);

    m_popover = new PopoverCarta(m_cliente, m_cache, this);
    m_popover->setWindowFlags(Qt::Popup);
    m_popover->hide();
    connect(m_popover, &PopoverCarta::adicionar, this, [this](const dominio::CartaPokemon& c) {
        // Aviso ao atingir o tamanho-alvo: pergunta antes de ultrapassar.
        int total = 0;
        for (const auto& it : m_deck.itens) total += it.quantidade;
        if (total >= m_deck.tamanho_alvo) {
            const auto resp = QMessageBox::question(this,
                QString("Limite de %1 cartas atingido").arg(m_deck.tamanho_alvo),
                QString("O deck já tem %1 carta(s). O alvo configurado é %2. "
                        "Adicionar mesmo assim?").arg(total).arg(m_deck.tamanho_alvo),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (resp != QMessageBox::Yes) return;
        }

        const auto resultado = simularAdicionarCarta(c);

        if (resultado == dominio::ResultadoAdicao::LimiteAtingido) {
            // Regra oficial Pokémon TCG: máximo 4 cartas com mesmo nome
            // LITERAL. Pokémon-EX, ex, V, VMAX, VSTAR, GX e Mega contam
            // como nomes diferentes (cada um tem seu próprio slot de 4).
            QMessageBox::information(this,
                QStringLiteral("Limite de 4 atingido"),
                QString("Já há 4 cópias de \"%1\" no deck. A regra oficial "
                        "do Pokémon TCG limita a 4 cartas com mesmo nome "
                        "(mecânicas como ex / V / VMAX / GX são nomes "
                        "distintos e não compartilham o limite).")
                    .arg(c.nome));
        } else if (resultado == dominio::ResultadoAdicao::LimiteAceSpecAtingido) {
            // F25.3: regra oficial — só 1 ACE SPEC por deck somando TODAS as
            // ACE SPEC (mesmo nomes diferentes). Mostrar qual já está no deck
            // ajuda o usuário a decidir entre remover a atual ou desistir.
            QString existente;
            for (const auto& it : m_deck.itens)
                if (it.subtipo_ace_spec) { existente = it.nome; break; }
            QMessageBox::information(this,
                QStringLiteral("Limite de 1 carta ACE SPEC por deck"),
                QString("\"%1\" é uma carta ACE SPEC. O deck já contém \"%2\". "
                        "A regra oficial do Pokémon TCG permite apenas 1 ACE SPEC "
                        "por deck — remova \"%2\" antes de adicionar \"%1\".")
                    .arg(c.nome, existente));
        }

        // Mantém o popover aberto e atualiza a contagem para permitir
        // múltiplas adições em sequência. Usuário fecha clicando fora.
        int novo_qtd = 0;
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == c.id) novo_qtd = it.quantidade;
        const bool basica = (c.supertipo == "Energy" && c.subtipos.contains("Basic"));
        m_popover->definirCarta(c, novo_qtd, basica);
    });
    connect(m_popover, &PopoverCarta::remover, this, [this](const dominio::CartaPokemon& c) {
        m_servico->remover(m_deck, c.id);
        rerenderizar();
        agendarSave();
        // Mesma política: mantém aberto. Se chegou a 0, popover ainda mostra
        // mas botão "−" fica desabilitado (PopoverCarta já cuida disso).
        int novo_qtd = 0;
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == c.id) novo_qtd = it.quantidade;
        const bool basica = (c.supertipo == "Energy" && c.subtipos.contains("Basic"));
        m_popover->definirCarta(c, novo_qtd, basica);
    });

    connect(m_painel_busca, &PainelBuscaCartas::cartaClicada, this,
            [this](const dominio::CartaPokemon& c) {
        // Algumas coleções (sv1, sv2…) vêm sem ptcgoCode no card endpoint —
        // resolver via consultarCartaPorId que tem fallback /sets/{id}.
        // Caso contrário, snapshot do deck fica com set_ptcgo vazio e a
        // busca posterior do popover/strip falha com 400.
        auto exibir = [this](dominio::CartaPokemon resolvida) {
            int qtd = 0;
            const bool basica = (resolvida.supertipo == "Energy"
                && resolvida.subtipos.contains("Basic"));
            for (const auto& it : m_deck.itens)
                if (it.carta_id_api == resolvida.id) qtd = it.quantidade;
            m_popover->definirCarta(resolvida, qtd, basica);
            m_popover->move(QCursor::pos());
            m_popover->show();
        };

        if (!c.colecao_ptcgo.isEmpty() || c.id.isEmpty()) {
            exibir(c);
            return;
        }
        QPointer<AbaDeckbuilder> self(this);
        m_servico_consulta->consultarCartaPorId(c.id,
            [self, c, exibir](dominio::CartaPokemon resolvida, QString erro) {
                if (!self) return;
                if (!erro.isEmpty()) { exibir(c); return; }
                exibir(resolvida);
            });
    });

    // Clique na linha da lista textual abre o popover com +/− para a carta
    connect(m_painel_lista, &PainelListaDeck::cartaSelecionada, this,
            [this](const QString& carta_id_api) {
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == carta_id_api) { abrirPopoverParaItem(it); return; }
    });

    // Strip horizontal: clicar mini-carta abre popover idêntico
    connect(m_strip, &StripCartasDeck::cartaClicada, this,
            [this](const QString& carta_id_api) {
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == carta_id_api) { abrirPopoverParaItem(it); return; }
    });

    // Pivots alterados: persistir no deck, agendar save e propagar ao painel de sinergia
    connect(m_painel_lista, &PainelListaDeck::pivotsAlterados, this,
            [this](const QStringList& ids) {
        m_deck.pivots = ids;
        agendarSave();
        m_painel_sinergia->setPivots(ids);
    });

    // F38: seleção alterada → habilita/desabilita o botão [Deletar selecionadas].
    connect(m_painel_lista, &PainelListaDeck::selecaoAlterada, this,
            [this](const QStringList& ids) {
        m_btn_deletar_selecionadas->setEnabled(!ids.isEmpty());
    });

    // Sinergia: carta selecionada para popover
    connect(m_painel_sinergia, &PainelSinergia::cartaSelecionadaParaPopover, this,
            [this](const dominio::CartaPokemon& carta) {
        int qtd = 0;
        const bool basica = (carta.supertipo == "Energy" && carta.subtipos.contains("Basic"));
        for (const auto& it : m_deck.itens)
            if (it.carta_id_api == carta.id) qtd = it.quantidade;
        m_popover->definirCarta(carta, qtd, basica);
        m_popover->move(QCursor::pos());
        m_popover->show();
    });

}

void AbaDeckbuilder::rerenderizar() {
    if (m_act_salvar_pdf) {
        m_act_salvar_pdf->setEnabled(!m_deck.itens.isEmpty());
    }

    const auto e = m_servico->validar(m_deck);
    m_painel_lista->atualizar(m_deck, e);
    m_strip->atualizar(m_deck);

    const int alvo = m_deck.tamanho_alvo;
    const QString rotulo_alvo = (alvo == 60)
        ? QStringLiteral("total oficial de 60")
        : QString("alvo de %1").arg(alvo);

    QString cor = tema::positivo();
    QString aviso;
    if (!e.nomes_acima_limite.isEmpty()) {
        cor = tema::negativo();
        aviso = QString(
            " <span style='color:%1;font-weight:normal;font-size:12px'>"
            "&nbsp;— limite de 4 violado: <b>%2</b></span>")
            .arg(tema::negativo(),
                 e.nomes_acima_limite.join(QStringLiteral(", ")));
    } else if (e.violou_limite_ace_spec) {
        // F25.3: deck contém ≥2 cartas ACE SPEC (cenário possível em decks
        // importados ou bancos antigos antes da regra ser aplicada).
        cor = tema::negativo();
        aviso = QString(
            " <span style='color:%1;font-weight:normal;font-size:12px'>"
            "&nbsp;— limite de 1 carta ACE SPEC por deck</span>")
            .arg(tema::negativo());
    } else if (!e.completo) {
        cor = tema::avisoTexto();
        const int delta = alvo - e.total;
        if (delta > 0) {
            aviso = QString(
                " <span style='color:%1;font-weight:normal;font-size:12px'>"
                "&nbsp;— faltam %2 carta(s) para o %3</span>")
                .arg(tema::avisoTexto()).arg(delta).arg(rotulo_alvo);
        } else {
            aviso = QString(
                " <span style='color:%1;font-weight:normal;font-size:12px'>"
                "&nbsp;— %2 carta(s) acima do %3</span>")
                .arg(tema::avisoTexto()).arg(-delta).arg(rotulo_alvo);
        }
    }
    m_lbl_validade->setText(QString("<b style='color:%1'>%2/%3 %4</b>%5")
        .arg(cor).arg(e.total).arg(alvo)
        .arg(e.valido ? "✓" : "⚠").arg(aviso));
}

dominio::ResultadoAdicao AbaDeckbuilder::simularAdicionarCarta(
    const dominio::CartaPokemon& carta)
{
    const auto resultado = m_servico->tentarAdicionar(m_deck, carta);
    if (resultado == dominio::ResultadoAdicao::Ok) {
        rerenderizar();
        agendarSave();
    }
    return resultado;
}

void AbaDeckbuilder::simularEditarNome(const QString& novo) {
    m_campo_nome->setText(novo);
}

void AbaDeckbuilder::simularClicarBotaoDeletar() {
    m_repo_decks->deletar(m_deck_id);
    emit deckDeletado(m_deck_id);
}

void AbaDeckbuilder::agendarSave() {
    m_deck.atualizado_em = QDateTime::currentMSecsSinceEpoch();
    m_timer_save->start();
}

void AbaDeckbuilder::salvar() {
    m_repo_decks->atualizar(m_deck);
}

void AbaDeckbuilder::simularAlternarPivot(const QString& id, bool marcar) {
    m_painel_lista->simularAlternarPivot(id, marcar);
}

void AbaDeckbuilder::simularAlternarSelecao(const QString& id, bool marcar) {
    m_painel_lista->simularAlternarSelecao(id, marcar);
}

void AbaDeckbuilder::simularConfirmarDeletarSelecionadas(bool confirmar) {
    if (!confirmar) return;
    const QStringList ids = m_painel_lista->selecao();
    if (ids.isEmpty()) return;
    m_servico->removerEmLote(m_deck, ids);
    m_painel_lista->limparSelecao();   // estado de seleção zerado pós-delete
    rerenderizar();
    agendarSave();
}

void AbaDeckbuilder::simularClicarSugerir() {
    if (!m_painel_sinergia->isVisible()) m_painel_sinergia->setVisible(true);
    m_painel_sinergia->setPivots(m_deck.pivots);
    m_painel_sinergia->simularClicarSugerir();
}

void AbaDeckbuilder::salvarDeckEmPdf() {
    if (m_deck.itens.isEmpty()) return;

    // Preparar nome de arquivo default (sanitizado).
    QString nome_arq = m_deck.nome;
    nome_arq.replace(QRegularExpression("[/\\\\?%*:|\"<>]"), QStringLiteral("_"));
    if (nome_arq.isEmpty()) nome_arq = QStringLiteral("deck");
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString default_path = QStringLiteral("%1/%2.pdf").arg(docs, nome_arq);

    const QString caminho = QFileDialog::getSaveFileName(
        this, "Salvar deck em PDF", default_path, "PDF (*.pdf)");
    if (caminho.isEmpty()) return;

    // Backfill in-memory de campos de snapshot que podem estar vazios em
    // decks pré-F26 (regulation_mark, subtipo_trainer, etc). Usa o cache
    // já populado por prefetchCartasDoDeck. Não persiste — só enriquece
    // a cópia enviada ao PDF.
    dominio::Deck deck_para_pdf = m_deck;
    for (auto& it : deck_para_pdf.itens) {
        const QString chave = it.set_ptcgo + "-" + it.numero;
        auto cIt = m_cartas_resolvidas.find(chave);
        if (cIt == m_cartas_resolvidas.end()) continue;
        const auto& carta = *cIt;
        if (it.regulation_mark.isEmpty())
            it.regulation_mark = carta.regulation_mark;
        if (it.subtipo_trainer.isEmpty() && it.supertipo == QStringLiteral("Trainer"))
            it.subtipo_trainer = dominio::resolverSubtipoTrainer(carta.subtipos);
        if (!it.subtipo_basic && it.supertipo == QStringLiteral("Energy")
            && carta.subtipos.contains(QStringLiteral("Basic")))
            it.subtipo_basic = true;
        if (!it.subtipo_ace_spec
            && carta.subtipos.contains(QStringLiteral("ACE SPEC")))
            it.subtipo_ace_spec = true;
        // F26: usar número impresso ("125/198") quando disponível.
        if (!carta.numero_impresso.isEmpty())
            it.numero = carta.numero_impresso;
    }

    // Validar deck (necessário para EstadoValidacao no cabeçalho).
    servico::ServicoDeckbuilder val;
    const dominio::EstadoValidacao estado = val.validar(deck_para_pdf);
    const QString formato = dominio::detectarFormato(deck_para_pdf);
    const QString html = m_exportador_pdf.gerarHtml(deck_para_pdf, estado, formato);

    QTextDocument doc;
    doc.setHtml(html);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Portrait);

    QPrintPreviewDialog preview(&printer, this);
    preview.setWindowTitle(QStringLiteral("Pré-visualizar: %1").arg(m_deck.nome));
    QPointer<AbaDeckbuilder> guard(this);
    QObject::connect(&preview, &QPrintPreviewDialog::paintRequested, this,
                     [&doc](QPrinter* p) { doc.print(p); });
    preview.exec();
    if (!guard) return;

    // QPrintPreviewDialog não retorna Accepted ao fechar (qualquer botão da
    // toolbar fecha como Rejected). O usuário já confirmou o caminho no
    // QFileDialog antes; portanto salva incondicionalmente após o preview.
    printer.setOutputFileName(caminho);
    doc.print(&printer);
    QFileInfo fi(caminho);
    if (!fi.exists() || fi.size() == 0) {
        QMessageBox::warning(this, QStringLiteral("Erro ao salvar"),
            QStringLiteral("Não foi possível salvar o arquivo em:\n%1").arg(caminho));
        return;
    }
    QMessageBox::information(this, QStringLiteral("PDF salvo"),
        QStringLiteral("Decklist salvo em:\n%1").arg(caminho));
}

void AbaDeckbuilder::abrirMenuExportar()
{
    if (m_btn_exportar) m_btn_exportar->showMenu();
}

void AbaDeckbuilder::exportarPdf()
{
    salvarDeckEmPdf();
}

} // namespace apresentacao
