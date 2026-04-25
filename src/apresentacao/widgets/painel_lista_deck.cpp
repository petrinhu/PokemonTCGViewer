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
    m_lista->clear();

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

            if (!basica) {
                // Container com checkbox + label
                auto* container = new QWidget(m_lista);
                auto* rowLayout = new QHBoxLayout(container);
                rowLayout->setContentsMargins(2, 1, 2, 1);
                rowLayout->setSpacing(4);

                auto* cb = new QCheckBox(container);
                cb->setChecked(m_pivots.contains(it.carta_id_api));
                cb->setEnabled(m_pivots.contains(it.carta_id_api)
                               || m_pivots.size() < LIMITE_PIVOTS);

                const QString linha = QString("%1 %2 %3 %4")
                    .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
                auto* lbl = new QLabel(linha, container);

                rowLayout->addWidget(cb);
                rowLayout->addWidget(lbl);
                rowLayout->addStretch();

                m_lista->setItemWidget(item, container);
                m_checkboxes.insert(it.carta_id_api, cb);

                connect(cb, &QCheckBox::toggled, this,
                    [this, id = it.carta_id_api](bool marcado) {
                        simularAlternarPivot(id, marcado);
                    });
            } else {
                const QString linha = QString("%1 %2 %3 %4")
                    .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
                item->setText(linha);
            }
        }
    };

    if (!p.isEmpty()) { adicionarSecao("Pokémon", totP); despejar(p); }
    if (!t.isEmpty()) { adicionarSecao("Trainer", totT); despejar(t); }
    if (!e.isEmpty()) { adicionarSecao("Energy",  totE); despejar(e); }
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

} // namespace apresentacao
