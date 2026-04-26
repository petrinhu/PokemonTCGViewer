#include "aba_vgc.h"

#include <QLabel>
#include <QStackedWidget>
#include <QString>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace apresentacao {

namespace {

QTextBrowser* criarPlaceholder(const QString& titulo, const QString& corpo)
{
    auto* w = new QTextBrowser();
    w->setObjectName("vgcPlaceholder");
    w->setOpenExternalLinks(true);
    const QString html = QStringLiteral("<div style='padding:24px;'>"
        "<h1>🚧 %1</h1>"
        "<h2>%2</h2>"
        "<p>%3</p>"
        "<p><i>%4</i></p>"
        "</div>")
        .arg(titulo,
             QObject::tr("Em construção, aguarde a versão 2.0"),
             corpo,
             QObject::tr("Fique de olho no changelog para acompanhar quando esta área ficar disponível."));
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

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName("vgcStack");

    m_idx_visao = m_stack->addWidget(criarPlaceholder(
        tr("Visão geral"),
        tr("Esta seção cobrirá os fundamentos do Pokémon VGC (Video Game Championships) — "
           "o formato competitivo oficial de batalhas em videogame da Pokémon Company. "
           "Diferente do TCG (que usa cartas físicas), o VGC é jogado nos jogos principais "
           "(Scarlet/Violet, futuras gerações) em duplas 4×4 com regras específicas.")));

    m_idx_regras = m_stack->addWidget(criarPlaceholder(
        tr("Regras de torneio"),
        tr("Detalhes do formato vigente: duplas 4 vs 4 (Doubles), banimentos da Restricted/Banned List, "
           "Terastal e Tera Type, Item Clause, Species Clause, mecânicas de Open Team Sheet, "
           "tempo por turno, formato Best-of-3 das fases finais.")));

    m_idx_equipe = m_stack->addWidget(criarPlaceholder(
        tr("Construção de equipe"),
        tr("Ferramentas para montar equipes competitivas: distribuição de EVs (Effort Values) "
           "e IVs (Individual Values), escolha de Naturezas, Habilidades e Itens, "
           "Movimentos e cobertura de tipos, validação contra a Restricted List atual.")));

    m_idx_estrategias = m_stack->addWidget(criarPlaceholder(
        tr("Estratégias e papéis"),
        tr("Conceitos táticos: arquétipos (Trick Room, Sun, Rain, Tailwind, Hyper Offense), "
           "papéis (Lead, Pivot, Setup Sweeper, Wallbreaker, Support, Redirect), "
           "previsões e mind games, calculadora de dano integrada, replays comentados.")));

    m_idx_recursos = m_stack->addWidget(criarPlaceholder(
        tr("Recursos do app para VGC"),
        tr("Funcionalidades planejadas: importação de equipes do PokéPaste/Pokémon Showdown, "
           "exportação no formato oficial, biblioteca de equipes salvas, integração com "
           "Smogon Damage Calculator, lista de torneios e resultados, ranking de meta.")));

    root->addWidget(m_stack, 1);
    m_stack->setCurrentIndex(m_idx_visao);
}

void AbaVgc::mostrarVisaoGeral()    { m_stack->setCurrentIndex(m_idx_visao); }
void AbaVgc::mostrarRegras()        { m_stack->setCurrentIndex(m_idx_regras); }
void AbaVgc::mostrarEquipe()        { m_stack->setCurrentIndex(m_idx_equipe); }
void AbaVgc::mostrarEstrategias()   { m_stack->setCurrentIndex(m_idx_estrategias); }
void AbaVgc::mostrarRecursosApp()   { m_stack->setCurrentIndex(m_idx_recursos); }

}  // namespace apresentacao
