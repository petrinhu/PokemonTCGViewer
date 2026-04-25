#include "strip_cartas_deck.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QMouseEvent>

namespace apresentacao {

namespace {

class MiniCarta : public QWidget {
    Q_OBJECT
public:
    MiniCarta(const QString& id, int qtd, QWidget* parent = nullptr)
        : QWidget(parent), m_id(id) {
        setFixedSize(60, 90);
        m_imagem = new QLabel(this);
        m_imagem->setGeometry(0, 0, 60, 84);
        m_imagem->setAlignment(Qt::AlignCenter);
        m_imagem->setStyleSheet(QString("background:%1; border-radius:3px;").arg(tema::borda()));
        m_badge = new QLabel(QString::number(qtd), this);
        m_badge->setGeometry(40, -2, 22, 22);
        m_badge->setAlignment(Qt::AlignCenter);
        m_badge->setStyleSheet(QString(
            "background:%1; color:white; border-radius:11px;"
            " font-weight:bold; font-size:11px;").arg(tema::acento()));
    }
    void definirImagem(const QPixmap& px) {
        if (!px.isNull())
            m_imagem->setPixmap(px.scaled(60, 84, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
    }
    QString id() const { return m_id; }

signals:
    void clicada(const QString& id);

protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) emit clicada(m_id);
    }

private:
    QString m_id;
    QLabel* m_imagem{nullptr};
    QLabel* m_badge{nullptr};
};

} // anon

StripCartasDeck::StripCartasDeck(dominio::IClienteHttp& cliente,
                                   dominio::IGerenciadorCache& cache,
                                   QWidget* parent)
    : QWidget(parent), m_cliente(cliente), m_cache(cache)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    m_scroll = new QScrollArea(this);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFixedHeight(110);

    m_container = new QWidget(m_scroll);
    m_linha = new QHBoxLayout(m_container);
    m_linha->setContentsMargins(4, 4, 4, 4);
    m_linha->setSpacing(6);
    m_linha->addStretch();
    m_scroll->setWidget(m_container);
    root->addWidget(m_scroll);
}

void StripCartasDeck::limpar() {
    while (auto* item = m_linha->takeAt(0)) {
        if (auto* w = item->widget()) w->deleteLater();
        delete item;
    }
    m_linha->addStretch();
}

void StripCartasDeck::atualizar(const dominio::Deck& deck) {
    limpar();
    for (const auto& it : deck.itens) {
        auto* mini = new MiniCarta(it.carta_id_api, it.quantidade, m_container);
        connect(mini, &MiniCarta::clicada, this, &StripCartasDeck::cartaClicada);
        m_linha->insertWidget(m_linha->count() - 1, mini);

        const QString possivel_url = QString(
            "https://images.pokemontcg.io/%1/%2.png"
        ).arg(it.set_ptcgo.toLower(), it.numero);

        if (auto dados = m_cache.recuperarImagem(possivel_url); dados.has_value()) {
            QPixmap px; px.loadFromData(*dados);
            mini->definirImagem(px);
        }
    }
}

} // namespace apresentacao

#include "strip_cartas_deck.moc"
