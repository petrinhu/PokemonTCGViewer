#include "aba_vgc.h"

#include <QLabel>
#include <QString>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace apresentacao {

namespace {

QTextBrowser* criarPlaceholder(const QString& titulo, const QString& corpo)
{
    auto* w = new QTextBrowser();
    w->setObjectName("vgcPlaceholder");
    w->setOpenExternalLinks(true);
    const QString html = QStringLiteral(
        "<div style='padding:24px;'>"
        "<h1>🚧 %1</h1>"
        "<h2>Em construção, aguarde a versão 2.0</h2>"
        "<p>%2</p>"
        "<p><i>Fique de olho no changelog para acompanhar quando esta área ficar disponível.</i></p>"
        "</div>")
        .arg(titulo, corpo);
    w->setHtml(html);
    return w;
}

}  // namespace

AbaVgc::AbaVgc(QWidget* parent)
    : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto* topo = new QLabel(
        QObject::tr("🎮 Pokémon VGC — Em construção, aguarde a versão 2.0"), this);
    topo->setObjectName("vgcCabecalho");
    topo->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold; padding:12px;"));
    topo->setAlignment(Qt::AlignCenter);
    root->addWidget(topo);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName("vgcTabs");

    m_tabs->addTab(
        criarPlaceholder(
            tr("Visão geral"),
            tr("Esta seção cobrirá os fundamentos do Pokémon VGC (Video Game Championships) — "
               "o formato competitivo oficial de batalhas em videogame da Pokémon Company. "
               "Diferente do TCG (que usa cartas físicas), o VGC é jogado nos jogos principais "
               "(Scarlet/Violet, futuras gerações) em duplas 4×4 com regras específicas.")),
        tr("Visão geral"));

    m_tabs->addTab(
        criarPlaceholder(
            tr("Regras de torneio"),
            tr("Detalhes do formato vigente: duplas 4 vs 4 (Doubles), banimentos da Restricted/Banned List, "
               "Terastal e Tera Type, Item Clause, Species Clause, mecânicas de Open Team Sheet, "
               "tempo por turno, formato Best-of-3 das fases finais.")),
        tr("Regras"));

    m_tabs->addTab(
        criarPlaceholder(
            tr("Construção de equipe"),
            tr("Ferramentas para montar equipes competitivas: distribuição de EVs (Effort Values) "
               "e IVs (Individual Values), escolha de Naturezas, Habilidades e Itens, "
               "Movimentos e cobertura de tipos, validação contra a Restricted List atual.")),
        tr("Equipe"));

    m_tabs->addTab(
        criarPlaceholder(
            tr("Estratégias e papéis"),
            tr("Conceitos táticos: arquétipos (Trick Room, Sun, Rain, Tailwind, Hyper Offense), "
               "papéis (Lead, Pivot, Setup Sweeper, Wallbreaker, Support, Redirect), "
               "previsões e mind games, calculadora de dano integrada, replays comentados.")),
        tr("Estratégias"));

    m_tabs->addTab(
        criarPlaceholder(
            tr("Recursos do app para VGC"),
            tr("Funcionalidades planejadas: importação de equipes do PokéPaste/Pokémon Showdown, "
               "exportação no formato oficial, biblioteca de equipes salvas, integração com "
               "Smogon Damage Calculator, lista de torneios e resultados, ranking de meta.")),
        tr("Recursos do app"));

    root->addWidget(m_tabs, 1);
}

}  // namespace apresentacao
