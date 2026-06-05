#include "painel_detalhe_carta.h"
#include "apresentacao/tema/tema.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPixmap>
#include <QBuffer>
#include <QDialog>
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QScreen>
#include <QApplication>
#include <QPointer>
#include <QDebug>

namespace apresentacao {

/*static*/ QString PainelDetalheCarta::pixmapUri(const QString& recurso, int w, int h)
{
    QPixmap px(recurso);
    if (px.isNull()) return {};
    px = px.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray ba;
    QBuffer buf(&ba);
    buf.open(QIODevice::WriteOnly);
    px.save(&buf, "PNG");
    buf.close();
    return "data:image/png;base64," + QString::fromLatin1(ba.toBase64());
}

/*static*/ QString PainelDetalheCarta::iconesCustoHtml(const QStringList& custo, int tamanho)
{
    if (custo.isEmpty()) return {};
    QString s;
    for (const QString& t : custo) {
        const QString uri = pixmapUri(QString(":/tipos/%1.png").arg(t), tamanho, tamanho);
        if (!uri.isEmpty())
            s += QString("<img src='%1' width='%2' height='%2' "
                         "style='vertical-align:middle'>&nbsp;").arg(uri).arg(tamanho);
        else
            s += QString("[%1]").arg(t);
    }
    return s;
}

PainelDetalheCarta::PainelDetalheCarta(
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent), m_cliente(cliente), m_cache(cache)
{
    configurarLayout();
}

void PainelDetalheCarta::configurarLayout()
{
    auto* layoutPrincipal = new QHBoxLayout(this);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);
    layoutPrincipal->setSpacing(24);

    m_imagem = new QLabel(this);
    m_imagem->setFixedSize(LARGURA_IMAGEM, ALTURA_IMAGEM);
    m_imagem->setAlignment(Qt::AlignCenter);
    m_imagem->setStyleSheet(
        QString("QLabel { border: 1px solid %1; border-radius: 8px; }")
            .arg(tema::borda()));
    m_imagem->setCursor(Qt::PointingHandCursor);
    m_imagem->installEventFilter(this);

    auto* layoutDireito = new QVBoxLayout();
    layoutDireito->setSpacing(6);

    m_titulo = new QLabel(this);
    m_titulo->setStyleSheet("font-size: 18px; font-weight: 600;");

    m_dados = new QLabel(this);
    m_dados->setWordWrap(true);
    m_dados->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_dados->setTextFormat(Qt::RichText);

    layoutDireito->addWidget(m_titulo);
    layoutDireito->addWidget(m_dados);
    layoutDireito->addStretch();

    layoutPrincipal->addWidget(m_imagem);
    layoutPrincipal->addLayout(layoutDireito, 1);
}

void PainelDetalheCarta::exibirCarregando()
{
    m_titulo->setText(tr("Carregando..."));
    m_dados->setText(
        QString("<span style='color:%1'>Buscando dados completos da carta...</span>")
            .arg(tema::subTexto()));
    m_imagem->setText("...");
    qDebug() << "PainelDetalheCarta: aguardando dados completos";
}

void PainelDetalheCarta::exibirErro(const QString& mensagem)
{
    qWarning() << "PainelDetalheCarta: erro —" << mensagem;
    m_titulo->setText(tr("Erro"));
    m_dados->setText(
        QString("<span style='color:%1'>%2</span>").arg(tema::negativo(), mensagem));
}

void PainelDetalheCarta::renderizarStats(const dominio::CartaPokemon& carta, QString& html) const
{
    const QString corTexto   = tema::texto();
    const QString corSubText = tema::subTexto();

    auto linha = [&](const QString& chave, const QString& valor) {
        if (!valor.isEmpty())
            html += QString("<b style='color:%1'>%2:</b> <span style='color:%3'>%4</span><br>")
                .arg(corSubText, chave, corTexto, valor);
    };

    linha("HP", carta.hp);

    if (!carta.tipos.isEmpty()) {
        QString tipoHtml = QString("<b style='color:%1'>Tipo:</b> ").arg(corSubText);
        for (const QString& t : carta.tipos) {
            const QString uri = pixmapUri(QString(":/tipos/%1.png").arg(t), TAMANHO_ICONE_GRANDE, TAMANHO_ICONE_GRANDE);
            if (!uri.isEmpty())
                tipoHtml += QString("<img src='%1' width='%2' height='%2' "
                                    "style='vertical-align:middle'>&nbsp;").arg(uri).arg(TAMANHO_ICONE_GRANDE);
            tipoHtml += QString("<span style='color:%1'>%2</span> ").arg(corTexto, t);
        }
        html += tipoHtml + "<br>";
    }

    linha("Subtipo",  carta.subtipos.join(", "));
    linha("Raridade", carta.raridade);
    linha("Coleção",  carta.colecao_nome);
    linha("Artista",  carta.artista);

    if (html.isEmpty())
        qWarning() << "PainelDetalheCarta: carta" << carta.id << "sem dados textuais";

    if (!carta.fraquezas.isEmpty()) {
        QStringList fq;
        for (const auto& f : carta.fraquezas)
            fq << QString("%1 %2").arg(f.tipo, f.valor);
        linha("Fraqueza", fq.join(", "));
    }

    if (!carta.resistencias.isEmpty()) {
        QStringList rs;
        for (const auto& r : carta.resistencias)
            rs << QString("%1 %2").arg(r.tipo, r.valor);
        linha("Resistência", rs.join(", "));
    }

    if (!carta.custo_recuo.isEmpty())
        html += QString("<b style='color:%1'>Recuo:</b> %2<br>")
            .arg(corSubText, iconesCustoHtml(carta.custo_recuo, TAMANHO_ICONE_PEQUENO));
}

void PainelDetalheCarta::renderizarHabilidades(const dominio::CartaPokemon& carta, QString& html) const
{
    const QString corTexto   = tema::texto();
    const QString corSubText = tema::subTexto();
    const QString corAcc     = tema::acento();

    QVector<dominio::Habilidade> habNormais, habVstar;
    for (const auto& h : carta.habilidades)
        (h.tipo.contains("VSTAR", Qt::CaseInsensitive) ? habVstar : habNormais).append(h);

    auto renderUma = [&](const dominio::Habilidade& h, bool vstar) {
        const QString labelCor  = vstar ? QStringLiteral("#C0992A") : corAcc;
        const QString labelText = vstar ? QStringLiteral("VSTAR POWER")
                                        : h.tipo.toUpper().replace("POKE-", "POKÉ ");
        html += QString("<span style='background:%1;color:white;border-radius:3px;"
                        "padding:1px 5px;font-size:10px;font-weight:600'>%2</span>"
                        "&nbsp;<b style='color:%3'>%4</b><br>")
            .arg(labelCor, labelText, corTexto, h.nome);
        if (!h.descricao.isEmpty())
            html += QString("&nbsp;&nbsp;<span style='color:%1;font-size:11px'>%2</span><br>")
                .arg(corSubText, h.descricao);
    };

    if (!habNormais.isEmpty()) {
        html += QString("<br><b style='color:%1'>Habilidades:</b><br>").arg(corSubText);
        for (const auto& h : habNormais) renderUma(h, false);
    }
    if (!habVstar.isEmpty()) {
        html += QString("<hr style='border:none;border-top:1px solid %1;margin:6px 0;'>").arg(corSubText);
        for (const auto& h : habVstar) renderUma(h, true);
    }
}

void PainelDetalheCarta::renderizarAtaques(const dominio::CartaPokemon& carta, QString& html) const
{
    const QString corTexto   = tema::texto();
    const QString corSubText = tema::subTexto();
    const QString corNeg     = tema::negativo();
    const QString corAcc     = tema::acentoTexto();  // usado como TEXTO "ATAQUE GX" (AUD-A11Y-3)

    QVector<dominio::Ataque> atkNormais, atkGx;
    for (const auto& a : carta.ataques)
        (a.nome.endsWith("-GX", Qt::CaseInsensitive) ? atkGx : atkNormais).append(a);

    auto renderUm = [&](const dominio::Ataque& a) {
        const QString custo = iconesCustoHtml(a.custo, TAMANHO_ICONE_PEQUENO);
        html += QString("&nbsp;&nbsp;%1<span style='color:%2'>%3</span>")
            .arg(custo.isEmpty() ? "&nbsp;&nbsp;" : custo + "&nbsp;", corTexto, a.nome);
        if (!a.dano.isEmpty())
            html += QString("&nbsp;<span style='color:%1;font-weight:600'>%2</span>").arg(corNeg, a.dano);
        if (!a.descricao.isEmpty())
            html += QString("<br>&nbsp;&nbsp;&nbsp;&nbsp;<span style='color:%1;font-size:11px'>%2</span>")
                .arg(corSubText, a.descricao);
        html += "<br>";
    };

    if (!atkNormais.isEmpty()) {
        html += QString("<br><b style='color:%1'>Ataques:</b><br>").arg(corSubText);
        for (const auto& a : atkNormais) renderUm(a);
    }
    if (!atkGx.isEmpty()) {
        html += QString("<hr style='border:none;border-top:1px solid %1;margin:6px 0;'>").arg(corSubText);
        html += QString("<span style='color:%1;font-size:11px;font-weight:600'>ATAQUE GX</span><br>").arg(corAcc);
        for (const auto& a : atkGx) renderUm(a);
    }
}

void PainelDetalheCarta::renderizarRegras(const dominio::CartaPokemon& carta, QString& html) const
{
    if (carta.regras.isEmpty()) return;

    const QString corTexto   = tema::texto();
    const QString corSubText = tema::subTexto();

    // Trainer (Item, Supporter, Tool) e Energy especial usam "Efeito".
    // Pokémon com `regras` (ex/V/GX) trazem aviso de regra do tipo — rotular como "Regras".
    const QString rotulo = carta.supertipo == QStringLiteral("Trainer")
                         ? QStringLiteral("Efeito")
                         : QStringLiteral("Regras");

    html += QString("<br><b style='color:%1'>%2:</b><br>").arg(corSubText, rotulo);
    for (const QString& r : carta.regras) {
        html += QString("&nbsp;&nbsp;<span style='color:%1;font-size:11px'>%2</span><br>")
            .arg(corTexto, r.toHtmlEscaped());
    }
}

void PainelDetalheCarta::exibirCarta(const dominio::CartaPokemon& carta)
{
    qDebug() << "PainelDetalheCarta: exibindo carta id=" << carta.id
             << "nome=" << carta.nome << "HP=" << carta.hp
             << "ataques=" << carta.ataques.size();

    const QString num      = carta.numero_impresso.isEmpty() ? carta.numero : carta.numero_impresso;
    const QString total    = carta.total_colecao > 0 ? QString::number(carta.total_colecao) : "?";
    const QString numTotal = num.isEmpty() ? QString() : num + "/" + total;

    m_titulo->setText(
        QString("%1<span style='color:%2;font-size:14px;'>%3%4%5</span>")
            .arg(carta.nome, tema::subTexto(),
                 numTotal.isEmpty()           ? QString() : "  " + numTotal,
                 carta.colecao_nome.isEmpty() ? QString() : " | ",
                 carta.colecao_nome));

    QString html;
    renderizarStats(carta, html);
    renderizarHabilidades(carta, html);
    renderizarAtaques(carta, html);
    renderizarRegras(carta, html);
    m_dados->setText(html);

    const QString urlImg = carta.url_imagem_grande.isEmpty()
        ? carta.url_imagem_pequena : carta.url_imagem_grande;
    qDebug() << "PainelDetalheCarta: carregando imagem url=" << urlImg;
    carregarImagem(urlImg);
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

void PainelDetalheCarta::carregarImagem(const QString& url)
{
    if (url.isEmpty()) {
        qWarning() << "PainelDetalheCarta: URL vazia — sem imagem";
        m_imagem->setText(tr("Sem imagem"));
        return;
    }

    if (auto dados = m_cache.recuperarImagem(url); dados.has_value()) {
        QPixmap px;
        if (px.loadFromData(*dados)) {
            qDebug() << "PainelDetalheCarta: cache hit url=" << url;
            m_pixmap_zoom = px;
            m_imagem->setPixmap(px.scaled(
                LARGURA_IMAGEM, ALTURA_IMAGEM, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            m_imagem->setText({});
            return;
        }
        qWarning() << "PainelDetalheCarta: dados corrompidos no cache para" << url;
    }

    m_imagem->setText(tr("Carregando..."));
    tentarFormatos(urlsComFallback(url));
}

void PainelDetalheCarta::tentarFormatos(const QStringList& urls)
{
    if (urls.isEmpty()) {
        qWarning() << "PainelDetalheCarta: todos os formatos falharam";
        m_imagem->setText(tr("Erro ao carregar\nimagem"));
        return;
    }

    const QString url = urls.first();
    const QStringList restantes = urls.mid(1);

    qDebug() << "PainelDetalheCarta: tentando" << url;

    m_cliente.get(url, {}, [self = QPointer<PainelDetalheCarta>(this), url, restantes](QByteArray dados, QString erro) {
        if (!self) return;
        if (!erro.isEmpty() || dados.isEmpty()) {
            qWarning() << "PainelDetalheCarta: falha" << url << erro
                       << "— tentando próximo formato";
            self->tentarFormatos(restantes);
            return;
        }

        QPixmap px;
        if (!px.loadFromData(dados)) {
            qWarning() << "PainelDetalheCarta: decodificação falhou" << url
                       << "— tentando próximo formato";
            self->tentarFormatos(restantes);
            return;
        }

        qDebug() << "PainelDetalheCarta: imagem ok" << url
                 << "(" << dados.size() << "bytes)";
        self->m_cache.salvarImagem(url, dados);
        self->m_pixmap_zoom = px;
        self->m_imagem->setPixmap(px.scaled(LARGURA_IMAGEM, ALTURA_IMAGEM, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        self->m_imagem->setText({});
    });
}

bool PainelDetalheCarta::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_imagem && event->type() == QEvent::MouseButtonPress
            && !m_pixmap_zoom.isNull()) {
        mostrarZoom();
        return true;
    }
    return QWidget::eventFilter(obj, event);
}

void PainelDetalheCarta::mostrarZoom()
{
    // Diálogo local — fecha ao clicar ou pressionar qualquer tecla
    class ZoomDialog : public QDialog {
    public:
        using QDialog::QDialog;
    protected:
        void mousePressEvent(QMouseEvent*) override { close(); }
        void keyPressEvent(QKeyEvent*)     override { close(); }
    };

    const QRect tela = QApplication::primaryScreen()->availableGeometry();
    const int maxW = int(tela.width()  * 0.90);
    const int maxH = int(tela.height() * 0.90);

    QPixmap px = m_pixmap_zoom.scaled(
        maxW, maxH, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    auto* dlg = new ZoomDialog(this,
        Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setCursor(Qt::PointingHandCursor);
    dlg->setToolTip(tr("Clique para fechar"));

    auto* lbl = new QLabel(dlg);
    lbl->setPixmap(px);
    lbl->setAlignment(Qt::AlignCenter);

    auto* layout = new QVBoxLayout(dlg);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(lbl);

    dlg->adjustSize();
    dlg->move(tela.center() - dlg->rect().center());
    dlg->exec();
}

} // namespace apresentacao
