#include "popover_carta.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/animacao_hover.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QPointer>
#include <QKeyEvent>

namespace apresentacao {

PopoverCarta::PopoverCarta(dominio::IClienteHttp& cliente,
                           dominio::IGerenciadorCache& cache,
                           QWidget* parent)
    : QWidget(parent), m_cliente(cliente), m_cache(cache)
{
    setMinimumWidth(220);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    m_imagem = new QLabel(this);
    m_imagem->setFixedSize(200, 280);
    m_imagem->setAlignment(Qt::AlignCenter);
    root->addWidget(m_imagem);

    m_titulo = new QLabel(this);
    m_titulo->setStyleSheet("font-weight:bold; font-size:13px");
    root->addWidget(m_titulo);

    m_stats = new QLabel(this);
    m_stats->setStyleSheet(QString("color:%1; font-size:11px").arg(tema::subTexto()));
    root->addWidget(m_stats);

    auto* botoes = new QHBoxLayout();
    m_btn_adicionar = new QPushButton(tr("+ Adicionar"), this);
    m_btn_adicionar->setObjectName("primary");
    m_btn_remover = new QPushButton("−", this);
    m_btn_remover->setObjectName("danger");
    m_btn_remover->setMaximumWidth(40);
    apresentacao::animacoes::aplicarHoverAnim(m_btn_adicionar);
    apresentacao::animacoes::aplicarHoverAnim(m_btn_remover);
    botoes->addWidget(m_btn_adicionar);
    botoes->addWidget(m_btn_remover);
    root->addLayout(botoes);

    connect(m_btn_adicionar, &QPushButton::clicked, this,
            [this]() { emit adicionar(m_carta); });
    connect(m_btn_remover, &QPushButton::clicked, this,
            [this]() { emit remover(m_carta); });
}

void PopoverCarta::definirCarta(const dominio::CartaPokemon& carta,
                                  int quantidade_no_deck, bool eh_basica)
{
    m_carta = carta;
    m_titulo->setText(QString("%1 · %2 %3")
        .arg(carta.nome, carta.colecao_ptcgo, carta.numero));
    m_stats->setText(QString("HP %1 · %2")
        .arg(carta.hp.isEmpty() ? "—" : carta.hp, carta.tipos.join("/")));

    if (eh_basica) {
        m_btn_adicionar->setEnabled(true);
        m_btn_adicionar->setText(QString("+ Adicionar (%1×)").arg(quantidade_no_deck));
    } else if (quantidade_no_deck >= 4) {
        m_btn_adicionar->setEnabled(false);
        m_btn_adicionar->setText(tr("× máx (4/4)"));
    } else {
        m_btn_adicionar->setEnabled(true);
        m_btn_adicionar->setText(QString("+ Adicionar (%1/4)").arg(quantidade_no_deck));
    }
    m_btn_remover->setEnabled(quantidade_no_deck > 0);

    const QString url = carta.url_imagem_grande.isEmpty()
        ? carta.url_imagem_pequena : carta.url_imagem_grande;
    if (url.isEmpty()) { m_imagem->setText(tr("Sem imagem")); return; }

    if (auto dados = m_cache.recuperarImagem(url); dados.has_value()) {
        QPixmap px;
        if (px.loadFromData(*dados)) {
            m_imagem->setPixmap(px.scaled(200, 280, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
            return;
        }
    }

    m_imagem->setText(tr("Carregando…"));
    QPointer<PopoverCarta> self(this);
    m_cliente.get(url, {}, [self, url](QByteArray dados, QString erro) {
        if (!self) return;
        if (!erro.isEmpty() || dados.isEmpty()) {
            self->m_imagem->setText(tr("Erro"));
            return;
        }
        self->m_cache.salvarImagem(url, dados);
        QPixmap px;
        if (!px.loadFromData(dados)) {
            self->m_imagem->setText(tr("Erro"));
            return;
        }
        self->m_imagem->setPixmap(px.scaled(200, 280, Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation));
    });
}

void PopoverCarta::keyPressEvent(QKeyEvent* e)
{
    switch (e->key()) {
        case Qt::Key_Plus:
        case Qt::Key_Insert:
            if (m_btn_adicionar->isEnabled()) emit adicionar(m_carta);
            return;
        case Qt::Key_Minus:
        case Qt::Key_Delete:
            if (m_btn_remover->isEnabled()) emit remover(m_carta);
            return;
        case Qt::Key_Escape:
            hide();
            return;
        default:
            QWidget::keyPressEvent(e);
    }
}

} // namespace apresentacao
