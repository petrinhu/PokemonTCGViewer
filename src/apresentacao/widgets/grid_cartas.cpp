#include "grid_cartas.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/fade_widget.h"

#include <QVBoxLayout>
#include <QStackedWidget>
#include <QMouseEvent>
#include <QKeyEvent>
#include <functional>
#include <QDebug>

namespace apresentacao {

// Subclasse interna sem Q_OBJECT — usa std::function para callback de clique.
class LabelCartaClicavel : public QLabel {
public:
    explicit LabelCartaClicavel(
        std::function<void()> ao_clicar,
        QWidget* parent = nullptr)
        : QLabel(parent), m_ao_clicar(std::move(ao_clicar))
    {
        setCursor(Qt::PointingHandCursor);
        // Acessibilidade (AUD-A11Y-1, WCAG 2.1.1): card alcançável por teclado
        // (Tab) e acionável por Enter/Espaço, com foco visível.
        setFocusPolicy(Qt::StrongFocus);
        setStyleSheet(
            QString("QLabel { background: %1; border: 1px solid %2; border-radius: 6px; color: %3; font-size: 11px; }"
                    "QLabel:hover { border-color: %4; }"
                    "QLabel:focus { border: 2px solid %5; }")
                .arg(tema::superficie(), tema::borda(), tema::subTexto(), tema::acento(), tema::focusHalo()));
    }

protected:
    void mousePressEvent(QMouseEvent* ev) override {
        if (ev->button() == Qt::LeftButton && m_ao_clicar)
            m_ao_clicar();
        QLabel::mousePressEvent(ev);
    }

    void keyPressEvent(QKeyEvent* ev) override {
        if (m_ao_clicar
            && (ev->key() == Qt::Key_Return || ev->key() == Qt::Key_Enter
                || ev->key() == Qt::Key_Space)) {
            m_ao_clicar();
            ev->accept();
            return;
        }
        QLabel::keyPressEvent(ev);
    }

private:
    std::function<void()> m_ao_clicar;
};

// ─── GridCartas ──────────────────────────────────────────────────────────────

void GridCartas::initLayout()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* stack = new QStackedWidget(this);

    // ── Página 0: scroll com grid ──
    m_scroll    = new QScrollArea(this);
    m_container = new QWidget(m_scroll);
    m_grid_layout = new QGridLayout(m_container);
    m_grid_layout->setSpacing(8);
    m_grid_layout->setContentsMargins(8, 8, 8, 8);

    m_scroll->setWidget(m_container);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    stack->addWidget(m_scroll);

    // ── Página 1: overlay de loading ──
    m_overlay = new QWidget(this);
    auto* overlayLayout = new QVBoxLayout(m_overlay);
    overlayLayout->setAlignment(Qt::AlignCenter);

    m_lbl_loading = new QLabel(m_overlay);
    m_lbl_loading->setAlignment(Qt::AlignCenter);
    m_lbl_loading->setStyleSheet("font-size: 15px; padding: 24px;");
    overlayLayout->addWidget(m_lbl_loading);

    stack->addWidget(m_overlay);

    layout->addWidget(stack);

    m_timer_spinner = new QTimer(this);
    m_timer_spinner->setInterval(120);
    connect(m_timer_spinner, &QTimer::timeout, this, [this, stack]() {
        if (stack->currentIndex() == 1)
            atualizarProgresso();
    });

    m_overlay->setProperty("stack_ptr", QVariant::fromValue(static_cast<void*>(stack)));
}

GridCartas::GridCartas(
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent), m_cliente(&cliente), m_cache(&cache)
{
    initLayout();
}

GridCartas::GridCartas(QWidget* parent)
    : QWidget(parent)
{
    initLayout();
}

void GridCartas::mostrarCarregando(const QString& mensagem)
{
    m_imagens_total      = 0;
    m_imagens_carregadas = 0;
    m_spinner_frame      = 0;
    m_lbl_loading->setText(mensagem);

    auto* stack = static_cast<QStackedWidget*>(
        m_overlay->property("stack_ptr").value<void*>());
    if (stack) stack->setCurrentIndex(1);
    apresentacao::animacoes::reanimar(m_overlay, 200);  // F32.1: fade-in do overlay

    m_timer_spinner->start();
}

void GridCartas::esconderCarregando()
{
    m_timer_spinner->stop();

    auto* stack = static_cast<QStackedWidget*>(
        m_overlay->property("stack_ptr").value<void*>());
    if (stack) stack->setCurrentIndex(0);
}

void GridCartas::atualizarProgresso()
{
    static const char* frames[] = { "|", "/", "—", "\\" };
    m_spinner_frame = (m_spinner_frame + 1) % 4;
    const char* spin = frames[m_spinner_frame];

    QString texto;
    if (m_imagens_total == 0) {
        texto = QString("%1  Buscando cartas...").arg(spin);
    } else {
        const int pct = (m_imagens_carregadas * 100) / m_imagens_total;
        texto = QString("%1  Carregando imagens... %2 / %3  (%4%)")
                    .arg(spin)
                    .arg(m_imagens_carregadas)
                    .arg(m_imagens_total)
                    .arg(pct);

        if (m_imagens_carregadas >= m_imagens_total) {
            esconderCarregando();
            return;
        }
    }
    m_lbl_loading->setText(texto);
}

void GridCartas::limpar()
{
    ++m_geracao;
    QLayoutItem* item;
    while ((item = m_grid_layout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    m_imagens_total      = 0;
    m_imagens_carregadas = 0;
}

void GridCartas::exibirCartas(const QVector<dominio::CartaPokemon>& cartas)
{
    limpar();

    int precisam_download = 0;
    if (m_cliente && m_cache) {
        for (const auto& c : cartas) {
            if (!c.url_imagem_pequena.isEmpty()) {
                if (!m_cache->recuperarImagem(c.url_imagem_pequena).has_value())
                    ++precisam_download;
            }
        }
    }
    m_imagens_total      = precisam_download;
    m_imagens_carregadas = 0;

    if (m_imagens_total > 0)
        atualizarProgresso();
    else
        esconderCarregando();

    for (int i = 0; i < cartas.size(); ++i) {
        const int linha  = i / COLUNAS;
        const int coluna = i % COLUNAS;
        const dominio::CartaPokemon carta = cartas[i];

        auto* label = new LabelCartaClicavel(
            [this, carta]() { emit cartaClicada(carta); },
            m_container
        );
        label->setFixedSize(LARGURA_CARD, ALTURA_CARD);
        label->setAlignment(Qt::AlignCenter);
        label->setAccessibleName(carta.nome.isEmpty() ? "Carta sem nome" : carta.nome);

        if (!carta.url_imagem_pequena.isEmpty() && m_cliente && m_cache) {
            label->setText(carta.nome.isEmpty() ? "..." : carta.nome);
            carregarImagem(carta.url_imagem_pequena, label, carta);
        } else {
            label->setText(
                QString("<span style='color:%1;font-size:10px'>Sem imagem<br>disponível</span>"
                        "<br><span style='color:%2;font-size:11px'>%3</span>")
                    .arg(tema::subTexto(), tema::texto(),
                         carta.nome.isEmpty() ? "?" : carta.nome));
            label->setTextFormat(Qt::RichText);
        }

        m_grid_layout->addWidget(label, linha, coluna);
    }
}

static QStringList urlsComFallback(const QString& url)
{
    if (url.isEmpty()) return {};
    QString base = url;
    for (const auto* ext : {".webp", ".jpg", ".png"}) {
        if (base.endsWith(ext)) { base.chop(qstrlen(ext)); break; }
    }
    return { base + ".webp", base + ".jpg", base + ".png" };
}

void GridCartas::carregarImagem(
    const QString& url,
    QLabel* label,
    const dominio::CartaPokemon& /*carta*/)
{
    if (auto dados = m_cache->recuperarImagem(url); dados.has_value()) {
        QPixmap px;
        if (px.loadFromData(*dados)) {
            label->setPixmap(px.scaled(LARGURA_CARD, ALTURA_CARD, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            label->setText({});
            return;
        }
    }

    tentarFormatos(urlsComFallback(url), QPointer<QLabel>(label), m_geracao);
}

void GridCartas::tentarFormatos(const QStringList& urls, QPointer<QLabel> label, int gen)
{
    if (!label) {
        qDebug() << "GridCartas: label destruído, descartando tentativa";
        return;
    }

    if (urls.isEmpty()) {
        if (m_geracao != gen) return;
        qWarning() << "GridCartas: todos os formatos falharam";
        ++m_imagens_carregadas;
        if (m_imagens_carregadas >= m_imagens_total) esconderCarregando();
        else atualizarProgresso();
        return;
    }

    const QString url      = urls.first();
    const QStringList rest = urls.mid(1);

    if (auto dados = m_cache->recuperarImagem(url); dados.has_value()) {
        if (m_geracao != gen) return;
        QPixmap px;
        if (px.loadFromData(*dados)) {
            qDebug() << "GridCartas: cache hit (fallback)" << url;
            label->setPixmap(px.scaled(LARGURA_CARD, ALTURA_CARD, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            label->setText({});
            ++m_imagens_carregadas;
            if (m_imagens_carregadas >= m_imagens_total) esconderCarregando();
            else atualizarProgresso();
            return;
        }
    }

    m_cliente->get(url, {}, [self = QPointer<GridCartas>(this), label, url, rest, gen](QByteArray dados, QString erro) {
        if (!self || !label || self->m_geracao != gen) return;

        if (!erro.isEmpty() || dados.isEmpty()) {
            qWarning() << "GridCartas: falha" << url << erro
                       << "— tentando próximo formato";
            self->tentarFormatos(rest, label, gen);
            return;
        }

        QPixmap px;
        if (!px.loadFromData(dados)) {
            qWarning() << "GridCartas: decodificação falhou" << url
                       << "— tentando próximo formato";
            self->tentarFormatos(rest, label, gen);
            return;
        }

        qDebug() << "GridCartas: imagem ok" << url
                 << "(" << dados.size() << "bytes)";
        self->m_cache->salvarImagem(url, dados);
        label->setPixmap(px.scaled(
            LARGURA_CARD, ALTURA_CARD, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        label->setText({});

        ++self->m_imagens_carregadas;
        if (self->m_imagens_carregadas >= self->m_imagens_total) self->esconderCarregando();
        else self->atualizarProgresso();
    });
}

} // namespace apresentacao
