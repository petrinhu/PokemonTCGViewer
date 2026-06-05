#include "aba_carta.h"
#include "dialogo_escolher_deck.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/animacoes/animacao_hover.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QTimer>
#include <QPushButton>
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>
#include <QPointer>

namespace apresentacao {

AbaCarta::AbaCarta(
    const dominio::CartaPokemon& carta,
    std::shared_ptr<servico::ServicoConsultaCartas> servico_cartas,
    std::shared_ptr<servico::ServicoResultadosCompetitivos> servico_resultados,
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
    std::shared_ptr<dominio::IServicoDeckbuilder> servico_deckbuilder,
    QWidget* parent)
    : QWidget(parent)
    , m_carta(carta)
    , m_servico_cartas(std::move(servico_cartas))
    , m_servico_resultados(std::move(servico_resultados))
    , m_cliente(cliente)
    , m_cache(cache)
    , m_repo_decks(std::move(repo_decks))
    , m_servico_deckbuilder(std::move(servico_deckbuilder))
{
    configurarLayout();
    carregarDetalhesCarta();
    // carregarResultados() é chamado após detalhes chegarem — garante ptcgoCode disponível
}

void AbaCarta::configurarLayout()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ── Barra de status + botão de ação ───────────────────────────────────
    auto* barra = new QWidget(this);
    barra->setFixedHeight(40);
    auto* barra_layout = new QHBoxLayout(barra);
    barra_layout->setContentsMargins(12, 0, 12, 0);
    barra_layout->setSpacing(8);

    m_lbl_status = new QLabel(barra);
    m_lbl_status->setContentsMargins(0, 0, 0, 0);
    m_lbl_status->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    m_lbl_status->setText(tr("Carregando dados da carta..."));
    barra_layout->addWidget(m_lbl_status, 1);

    auto* btn_add = new QPushButton(tr("+ Adicionar a deck"), barra);
    btn_add->setObjectName("primary");
    apresentacao::animacoes::aplicarHoverAnim(btn_add);
    connect(btn_add, &QPushButton::clicked, this, &AbaCarta::aoClicarAdicionarADeck);
    barra_layout->addWidget(btn_add);

    layout->addWidget(barra);

    // Separador abaixo da barra de status
    auto* sep = new QFrame(this);
    sep->setObjectName("separador");
    sep->setFixedHeight(1);
    sep->setFrameShape(QFrame::NoFrame);
    layout->addWidget(sep);

    m_painel_detalhe = new PainelDetalheCarta(m_cliente, m_cache, this);
    m_painel_detalhe->exibirCarregando();
    layout->addWidget(m_painel_detalhe);

    auto* linha = new QFrame(this);
    linha->setObjectName("separador");
    linha->setFixedHeight(1);
    linha->setFrameShape(QFrame::NoFrame);
    layout->addWidget(linha);

    m_painel_resultados = new PainelResultadosTorneios(this);
    m_painel_resultados->exibirCarregando();
    layout->addWidget(m_painel_resultados);
}

void AbaCarta::mostrarStatus(const QString& mensagem, bool erro)
{
    m_lbl_status->setStyleSheet(
        QString("color: %1; font-size: 12px;")
            .arg(erro ? tema::negativo() : tema::positivo()));
    m_lbl_status->setText("  " + mensagem);

    if (!erro) {
        QTimer::singleShot(5000, m_lbl_status, [this]() {
            m_lbl_status->setStyleSheet({});
            m_lbl_status->setText("  " + m_carta.nome);
        });
    }
}

void AbaCarta::carregarDetalhesCarta()
{
    qDebug() << "AbaCarta: buscando detalhes completos para id=" << m_carta.id;

    m_servico_cartas->consultarCartaPorId(m_carta.id,
        [self = QPointer<AbaCarta>(this)](dominio::CartaPokemon carta, QString erro) {
            if (!self) return;
            if (!erro.isEmpty()) {
                qWarning() << "AbaCarta: erro ao buscar detalhes de"
                           << self->m_carta.id << ":" << erro;
                self->m_painel_detalhe->exibirErro("Erro ao carregar detalhes: " + erro);
                self->mostrarStatus("Erro ao carregar dados: " + erro, true);
                return;
            }

            qDebug() << "AbaCarta: detalhes recebidos para" << carta.nome
                     << "| HP:" << carta.hp
                     << "| tipos:" << carta.tipos
                     << "| numero:" << carta.numero_impresso
                     << "| ataques:" << carta.ataques.size();

            self->m_carta = carta;          // ptcgoCode agora disponível
            self->m_painel_detalhe->exibirCarta(carta);
            self->carregarResultados();     // usa ptcgoCode/numero da carta fresca
            self->mostrarStatus(
                QString("%1 — %2 | HP %3 | %4")
                    .arg(carta.nome)
                    .arg(carta.numero_impresso.isEmpty()
                         ? carta.colecao_nome : carta.numero_impresso + "  " + carta.colecao_nome)
                    .arg(carta.hp.isEmpty() ? "?" : carta.hp)
                    .arg(carta.tipos.isEmpty() ? carta.supertipo : carta.tipos.join("/")),
                false);
        });
}

void AbaCarta::carregarResultados()
{
    qDebug() << "AbaCarta: buscando resultados competitivos para" << m_carta.nome;

    // Usa ptcgoCode/numero (ex: "TWM/130") se disponível — permite URL direta no Limitless.
    // Fallback para nome da carta quando ptcgoCode não está nos metadados.
    const QString chave = (!m_carta.colecao_ptcgo.isEmpty() && !m_carta.numero.isEmpty())
        ? m_carta.colecao_ptcgo + "/" + m_carta.numero
        : m_carta.nome;
    qDebug() << "AbaCarta: buscando resultados com chave" << chave;
    m_servico_resultados->buscarResultados(chave, 20,
        [self = QPointer<AbaCarta>(this)](QVector<dominio::ResultadoCompetitivo> resultados, QString erro) {
            if (!self) return;
            if (!erro.isEmpty()) {
                qWarning() << "AbaCarta: erro ao buscar resultados:" << erro;
                self->m_painel_resultados->exibirErro("Erro ao buscar resultados: " + erro);
                return;
            }
            qDebug() << "AbaCarta: recebidos" << resultados.size()
                     << "resultados competitivos";
            self->m_painel_resultados->exibirResultados(resultados);
        });
}

void AbaCarta::aoClicarAdicionarADeck()
{
    if (!m_repo_decks || !m_servico_deckbuilder) {
        qWarning() << "AbaCarta: repo_decks ou servico_deckbuilder nao configurados";
        return;
    }

    DialogoEscolherDeck dlg(m_repo_decks, this);
    if (dlg.exec() != QDialog::Accepted) return;
    const QString deck_id = dlg.deckEscolhido();
    if (deck_id.isEmpty()) return;

    auto deck_opt = m_repo_decks->buscar(deck_id);
    if (!deck_opt) {
        QMessageBox::warning(this, tr("Deck não encontrado"),
            tr("O deck selecionado não pôde ser localizado."));
        return;
    }
    auto deck = *deck_opt;

    const auto resultado = m_servico_deckbuilder->tentarAdicionar(deck, m_carta);
    if (resultado == dominio::ResultadoAdicao::LimiteAtingido) {
        QMessageBox::warning(this, tr("Limite atingido"),
            tr("Já há 4 cópias de \"%1\" no deck \"%2\" (somando "
               "mecânicas ex/V/VMAX/VSTAR/GX).")
                .arg(m_carta.nome, deck.nome));
        return;
    }

    deck.atualizado_em = QDateTime::currentMSecsSinceEpoch();
    m_repo_decks->atualizar(deck);
    QMessageBox::information(this, tr("Adicionada"),
        tr("\"%1\" adicionada ao deck \"%2\".").arg(m_carta.nome, deck.nome));
}

} // namespace apresentacao
