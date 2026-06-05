#include "painel_lista_deck.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidgetItem>
#include <QLabel>
#include <QFont>
#include <QColor>

namespace apresentacao {

PainelListaDeck::PainelListaDeck(QWidget* parent) : QWidget(parent) {
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    m_lista = new QListWidget(this);
    QFont f("Monospace");
    f.setStyleHint(QFont::TypeWriter);
    m_lista->setFont(f);
    l->addWidget(m_lista);

    connect(m_lista, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        const QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty()) emit cartaSelecionada(id);
    });
}

void PainelListaDeck::atualizar(const dominio::Deck& deck,
                                const dominio::EstadoValidacao& validacao) {
    m_deck_atual      = deck;
    m_validacao_atual = validacao;

    // Limpar checkboxes antes de destruir os itens
    m_checkboxes.clear();
    m_checkboxes_selecao.clear();
    m_lista->clear();

    // F38: filtra a seleção mantendo apenas ids ainda presentes no deck
    // (após delete em lote, ids removidos não devem permanecer na lista).
    {
        QStringList filtrada;
        for (const auto& it : deck.itens)
            if (m_selecao.contains(it.carta_id_api)) filtrada << it.carta_id_api;
        if (filtrada != m_selecao) {
            m_selecao = filtrada;
            emit selecaoAlterada(m_selecao);
        }
    }

    auto adicionarSecao = [this](const QString& rotulo, int total) {
        auto* h = new QListWidgetItem(QString("%1: %2").arg(rotulo).arg(total));
        h->setFlags(Qt::NoItemFlags);
        h->setForeground(QColor(tema::subTexto()));
        m_lista->addItem(h);
    };

    QVector<dominio::DeckItem> p, t, e;
    int totP = 0, totT = 0, totE = 0;
    for (const auto& it : deck.itens) {
        if (it.supertipo == "Pokémon") { p << it; totP += it.quantidade; }
        else if (it.supertipo == "Trainer") { t << it; totT += it.quantidade; }
        else { e << it; totE += it.quantidade; }
    }

    auto despejar = [this](const QVector<dominio::DeckItem>& v) {
        for (const auto& it : v) {
            const bool basica = (it.supertipo == QStringLiteral("Energy") && it.subtipo_basic);

            auto* item = new QListWidgetItem();
            item->setData(Qt::UserRole, it.carta_id_api);
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            m_lista->addItem(item);

            // F38: container com 2 colunas de checkbox para TODOS os itens
            // (inclusive energia básica). Coluna 1 = pivot Sinergia (apenas
            // não-básicas). Coluna 2 = seleção em massa para deletar (todos).
            auto* container = new QWidget(m_lista);
            auto* rowLayout = new QHBoxLayout(container);
            rowLayout->setContentsMargins(2, 1, 2, 1);
            rowLayout->setSpacing(4);

            // Coluna 1: pivot (placeholder em básicas para alinhar a coluna).
            QCheckBox* cb_pivot = nullptr;
            if (!basica) {
                cb_pivot = new QCheckBox(container);
                cb_pivot->setObjectName(QStringLiteral("cbPivot"));
                cb_pivot->setToolTip(tr("Marcar como pivô para Sinergia"));
                cb_pivot->setAccessibleName(tr("Marcar %1 como pivô para Sinergia").arg(it.nome));
                cb_pivot->setChecked(m_pivots.contains(it.carta_id_api));
                cb_pivot->setEnabled(m_pivots.contains(it.carta_id_api)
                                     || m_pivots.size() < LIMITE_PIVOTS);
                rowLayout->addWidget(cb_pivot);
                m_checkboxes.insert(it.carta_id_api, cb_pivot);
                connect(cb_pivot, &QCheckBox::toggled, this,
                    [this, id = it.carta_id_api](bool marcado) {
                        simularAlternarPivot(id, marcado);
                    });
            } else {
                // Spacer com largura aproximada de uma checkbox para alinhar.
                auto* spacer = new QWidget(container);
                spacer->setFixedWidth(18);
                rowLayout->addWidget(spacer);
            }

            // Coluna 2: seleção em massa (todos os itens, inclusive básicas).
            auto* cb_sel = new QCheckBox(container);
            cb_sel->setObjectName(QStringLiteral("cbSelecionar"));
            cb_sel->setToolTip(tr("Selecionar para deletar"));
            cb_sel->setAccessibleName(tr("Selecionar %1 para deletar").arg(it.nome));
            cb_sel->setChecked(m_selecao.contains(it.carta_id_api));
            rowLayout->addWidget(cb_sel);
            m_checkboxes_selecao.insert(it.carta_id_api, cb_sel);
            connect(cb_sel, &QCheckBox::toggled, this,
                [this, id = it.carta_id_api](bool marcado) {
                    simularAlternarSelecao(id, marcado);
                });

            const QString linha = QString("%1 %2 %3 %4")
                .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
            auto* lbl = new QLabel(linha, container);
            rowLayout->addWidget(lbl);
            rowLayout->addStretch();

            m_lista->setItemWidget(item, container);
        }
    };

    if (!p.isEmpty()) { adicionarSecao(tr("Pokémon"), totP); despejar(p); }
    if (!t.isEmpty()) { adicionarSecao(tr("Trainer"), totT); despejar(t); }
    if (!e.isEmpty()) { adicionarSecao(tr("Energy"),  totE); despejar(e); }
}

void PainelListaDeck::setPivots(const QStringList& ids) {
    m_pivots = ids;
    if (!m_deck_atual.itens.isEmpty())
        atualizar(m_deck_atual, m_validacao_atual);
}

int PainelListaDeck::contagemCheckboxesVisiveis() const {
    return m_checkboxes.size();
}

bool PainelListaDeck::checkboxHabilitado(const QString& id) const {
    auto* cb = m_checkboxes.value(id, nullptr);
    return cb && cb->isEnabled();
}

void PainelListaDeck::simularAlternarPivot(const QString& id, bool marcar) {
    if (marcar) {
        if (!m_pivots.contains(id) && m_pivots.size() < LIMITE_PIVOTS)
            m_pivots.append(id);
    } else {
        m_pivots.removeAll(id);
    }
    emit pivotsAlterados(m_pivots);
    for (auto it = m_checkboxes.begin(); it != m_checkboxes.end(); ++it) {
        const bool marcado = m_pivots.contains(it.key());
        it.value()->setEnabled(marcado || m_pivots.size() < LIMITE_PIVOTS);
        const QSignalBlocker blocker(it.value());
        it.value()->setChecked(marcado);
    }
}

void PainelListaDeck::setSelecao(const QStringList& ids) {
    m_selecao = ids;
    for (auto it = m_checkboxes_selecao.begin(); it != m_checkboxes_selecao.end(); ++it) {
        const QSignalBlocker blocker(it.value());
        it.value()->setChecked(m_selecao.contains(it.key()));
    }
    emit selecaoAlterada(m_selecao);
}

void PainelListaDeck::simularAlternarSelecao(const QString& id, bool marcar) {
    if (marcar) {
        if (!m_selecao.contains(id)) m_selecao.append(id);
    } else {
        m_selecao.removeAll(id);
    }
    if (auto* cb = m_checkboxes_selecao.value(id, nullptr)) {
        const QSignalBlocker blocker(cb);
        cb->setChecked(marcar);
    }
    emit selecaoAlterada(m_selecao);
}

void PainelListaDeck::limparSelecao() {
    if (m_selecao.isEmpty()) return;
    m_selecao.clear();
    for (auto it = m_checkboxes_selecao.begin(); it != m_checkboxes_selecao.end(); ++it) {
        const QSignalBlocker blocker(it.value());
        it.value()->setChecked(false);
    }
    emit selecaoAlterada(m_selecao);
}

} // namespace apresentacao
