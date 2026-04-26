#include "painel_resultados_torneios.h"
#include "apresentacao/tema/tema.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QScrollBar>

namespace apresentacao {

PainelResultadosTorneios::PainelResultadosTorneios(QWidget* parent)
    : QWidget(parent)
{
    configurarLayout();
}

void PainelResultadosTorneios::configurarLayout()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 8, 16, 8);
    layout->setSpacing(8);

    auto* lblTitulo = new QLabel(tr("Resultados em Torneios  (Limitless TCG):"), this);
    lblTitulo->setStyleSheet("font-weight: 600;");
    layout->addWidget(lblTitulo);

    m_tabela = new QTableWidget(0, 5, this);
    m_tabela->setHorizontalHeaderLabels(
        {"Torneio", "Data", "Colocação", "Deck", "Jogador"});

    m_tabela->horizontalHeader()->setStretchLastSection(true);
    m_tabela->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tabela->verticalHeader()->setVisible(false);
    m_tabela->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tabela->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tabela->setAlternatingRowColors(true);

    const int alturaHeader = m_tabela->horizontalHeader()->height();
    m_tabela->setMinimumHeight(alturaHeader + LINHAS_VISIVEIS * ALTURA_LINHA);
    m_tabela->setMaximumHeight(alturaHeader + LINHAS_VISIVEIS * ALTURA_LINHA);

    layout->addWidget(m_tabela);
}

void PainelResultadosTorneios::exibirCarregando()
{
    m_tabela->clearContents();
    m_tabela->setRowCount(1);
    auto* item = new QTableWidgetItem("Buscando resultados...");
    item->setForeground(QColor(tema::subTexto()));
    m_tabela->setItem(0, 0, item);
    m_tabela->setSpan(0, 0, 1, 5);
}

void PainelResultadosTorneios::exibirErro(const QString& mensagem)
{
    m_tabela->clearContents();
    m_tabela->setRowCount(1);
    auto* item = new QTableWidgetItem(mensagem);
    item->setForeground(QColor(tema::negativo()));
    m_tabela->setItem(0, 0, item);
    m_tabela->setSpan(0, 0, 1, 5);
}

void PainelResultadosTorneios::exibirResultados(
    const QVector<dominio::ResultadoCompetitivo>& resultados)
{
    m_tabela->clearContents();
    m_tabela->setSpan(0, 0, 1, 1);
    m_tabela->setRowCount(resultados.size());

    for (int i = 0; i < resultados.size(); ++i) {
        const auto& r = resultados[i];

        m_tabela->setRowHeight(i, ALTURA_LINHA);
        m_tabela->setItem(i, 0, new QTableWidgetItem(r.nome_torneio));
        m_tabela->setItem(i, 1, new QTableWidgetItem(
            r.data.isValid() ? r.data.toString("yyyy-MM-dd") : QString()));
        const bool temRecord = r.vitorias > 0 || r.derrotas > 0 || r.empates > 0;
        m_tabela->setItem(i, 2, new QTableWidgetItem(
            temRecord
                ? QString("%1º  (%2-%3-%4)")
                    .arg(r.colocacao).arg(r.vitorias).arg(r.derrotas).arg(r.empates)
                : QString("%1º").arg(r.colocacao)));
        m_tabela->setItem(i, 3, new QTableWidgetItem(r.deck_nome));
        m_tabela->setItem(i, 4, new QTableWidgetItem(
            r.nome_jogador.isEmpty() ? r.jogador : r.nome_jogador));
    }

    if (resultados.isEmpty()) {
        exibirErro("Nenhum resultado competitivo encontrado para esta carta.");
    } else {
        const int alturaHeader = m_tabela->horizontalHeader()->height();
        m_tabela->setMaximumHeight(resultados.size() > LINHAS_VISIVEIS
            ? alturaHeader + LINHAS_VISIVEIS * ALTURA_LINHA + 20
            : alturaHeader + resultados.size() * ALTURA_LINHA + 4);
    }
}

} // namespace apresentacao
