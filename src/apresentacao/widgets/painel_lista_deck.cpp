#include "painel_lista_deck.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QListWidgetItem>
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

void PainelListaDeck::atualizar(const dominio::Deck& deck) {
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
            const QString linha = QString("%1 %2 %3 %4")
                .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
            auto* w = new QListWidgetItem(linha);
            w->setData(Qt::UserRole, it.carta_id_api);
            m_lista->addItem(w);
        }
    };

    if (!p.isEmpty()) { adicionarSecao("Pokémon", totP); despejar(p); }
    if (!t.isEmpty()) { adicionarSecao("Trainer", totT); despejar(t); }
    if (!e.isEmpty()) { adicionarSecao("Energy",  totE); despejar(e); }
}

} // namespace apresentacao
