#include "tema.h"
#include "apresentacao/tema/notificador.h"
#include "apresentacao/configuracoes/chaves_settings.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QPainter>
#include <QProxyStyle>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>
#include <QPalette>

// Q_INIT_RESOURCE deve ser chamado fora de qualquer namespace.
// Garante que o QRC seja inicializado quando a lib é linkada estaticamente.
static void inicializarRecursos()
{
    Q_INIT_RESOURCE(recursos);
}

namespace tema {

// ── Paleta: Breeze Light / Breeze Dark ───────────────────────────────────────
namespace Cor {
    // Breeze Light
    const QString FundoClaro      = QStringLiteral("#EFF0F1");
    const QString SuperficieClaro = QStringLiteral("#FFFFFF");
    const QString BordaClaro      = QStringLiteral("#BDC3C7");
    const QString TextoClaro      = QStringLiteral("#232629");
    const QString SubTextoClaro   = QStringLiteral("#7F8C8D");
    const QString AcentoClaro     = QStringLiteral("#3DAEE9");
    const QString PositivoClaro   = QStringLiteral("#27AE60");
    const QString NegativoClaro   = QStringLiteral("#DA4453");

    // Variantes para feedback visual de :hover / :pressed
    const QString AcentoHover     = QStringLiteral("#5DBEEC");
    const QString AcentoPressed   = QStringLiteral("#1D8EC9");
    const QString NegativoHover   = QStringLiteral("#E5605E");
    const QString NegativoPressed = QStringLiteral("#B53A47");

    // Breeze Dark
    const QString FundoEscuro      = QStringLiteral("#31363B");
    const QString SuperficieEscuro = QStringLiteral("#1B1E20");
    const QString BordaEscuro      = QStringLiteral("#575B5F");
    const QString TextoEscuro      = QStringLiteral("#EFF0F1");
    const QString SubTextoEscuro   = QStringLiteral("#7F8C8D");
    const QString AcentoEscuro     = QStringLiteral("#3DAEE9");
    const QString PositivoEscuro   = QStringLiteral("#27AE60");
    const QString NegativoEscuro   = QStringLiteral("#DA4453");
    const QString AvisoClaro       = QStringLiteral("#F39C12");
    const QString AvisoEscuro      = QStringLiteral("#F39C12");
    const QString HoverClaro       = QStringLiteral("#D0E9F6");
    const QString HoverEscuro      = QStringLiteral("#3B4045");
    const QString AlternadaClaro   = QStringLiteral("#F5F5F5");
    const QString AlternadaEscuro  = QStringLiteral("#232629");
    // FocusHalo é o mesmo acento — separado para que F32.1 possa interpolar com alpha
    const QString FocusHaloClaro   = QStringLiteral("#3DAEE9");
    const QString FocusHaloEscuro  = QStringLiteral("#3DAEE9");
}

// ── Estado do modo ────────────────────────────────────────────────────────────
static ModoTema g_modo = ModoTema::Auto;

static bool eEscuro()
{
    switch (g_modo) {
        case ModoTema::Claro:  return false;
        case ModoTema::Escuro: return true;
        case ModoTema::Auto:
        default:
            return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    }
}

ModoTema modoAtual() { return g_modo; }

// ── Token getters ─────────────────────────────────────────────────────────────
QString acento()    { return eEscuro() ? Cor::AcentoEscuro     : Cor::AcentoClaro;     }
QString negativo()  { return eEscuro() ? Cor::NegativoEscuro   : Cor::NegativoClaro;   }
QString positivo()  { return eEscuro() ? Cor::PositivoEscuro   : Cor::PositivoClaro;   }
QString fundo()     { return eEscuro() ? Cor::FundoEscuro      : Cor::FundoClaro;      }
QString superficie(){ return eEscuro() ? Cor::SuperficieEscuro : Cor::SuperficieClaro; }
QString texto()     { return eEscuro() ? Cor::TextoEscuro      : Cor::TextoClaro;      }
QString subTexto()  { return eEscuro() ? Cor::SubTextoEscuro   : Cor::SubTextoClaro;   }
QString borda()     { return eEscuro() ? Cor::BordaEscuro      : Cor::BordaClaro;      }
QString aviso()     { return eEscuro() ? Cor::AvisoEscuro      : Cor::AvisoClaro;      }
QString branco()    { return QStringLiteral("#ffffff"); }
QString hover()     { return eEscuro() ? Cor::HoverEscuro     : Cor::HoverClaro;     }
QString alternada() { return eEscuro() ? Cor::AlternadaEscuro : Cor::AlternadaClaro; }
QString focusHalo() { return eEscuro() ? Cor::FocusHaloEscuro : Cor::FocusHaloClaro; }

QColor acentoCor()     { return QColor(acento());     }
QColor hoverCor()      { return QColor(hover());      }
QColor superficieCor() { return QColor(superficie()); }
QColor fundoCor()      { return QColor(fundo());      }
QColor textoCor()      { return QColor(texto());      }
QColor positivoCor()   { return QColor(positivo());   }
QColor negativoCor()   { return QColor(negativo());   }

// ── Geração do QSS ───────────────────────────────────────────────────────────
// Cada helper recebe a paleta inteira mas chama `arg()` apenas com os campos
// que usa, com placeholders %1..%N renumerados localmente — caso contrário,
// QString emite warning "argument(s) missing" para cada placeholder ausente
// na fmtstring.
struct PaletaQss {
    QString txt, bg, surf, acc, sub, neg, brd, alt, hov;
    QString accHover, accPressed, negHover, negPressed;
};

static QString qssGlobal(const PaletaQss& p)
{
    // Args usados: %1=txt %2=bg %3=surf %4=acc %5=sub %6=brd %7=hov
    return QStringLiteral(R"(
        QWidget { font-family:"Inter"; font-size:13px; color:%1; background-color:%2; outline:0; }
        QMainWindow, QDialog { background-color:%2; }
        QMenuBar { background-color:%2; border-bottom:1px solid %6; padding:1px 0; }
        QMenuBar::item { padding:4px 10px; background:transparent; border-radius:4px; }
        QMenuBar::item:selected { background-color:%7; }
        QMenuBar::item:pressed  { background-color:%6; }
        QMenu { background-color:%3; border:1px solid %6; border-radius:6px; padding:4px 0; }
        QMenu::item { padding:5px 28px 5px 16px; border-radius:4px; margin:1px 4px; }
        QMenu::item:selected { background-color:%4; color:white; }
        QMenu::item:disabled { color:%5; }
        QMenu::separator { height:1px; background:%6; margin:3px 8px; }
        QMenu::indicator { width:14px; height:14px; }
        QFrame#surface { background-color:%3; border-radius:8px; border:1px solid %6; }
        QFrame#separador { background-color:%6; border:none; min-height:1px; max-height:1px; }
        QScrollArea { border:none; }
    )").arg(p.txt, p.bg, p.surf, p.acc, p.sub, p.brd, p.hov);
}

static QString qssBotoes(const PaletaQss& p)
{
    // Args usados: %1=txt %2=surf %3=acc %4=sub %5=brd %6=hov
    //              %7=accHover %8=accPressed %9=neg
    const QString base = QStringLiteral(R"(
        QPushButton#primary { background-color:%3; color:white; border:none;
            border-radius:6px; padding:6px 18px; font-weight:500; }
        QPushButton#primary:hover   { background-color:%7; }
        QPushButton#primary:pressed { background-color:%8; }
        QPushButton#primary:disabled { background-color:%4; color:%5; }
        QPushButton#danger { background-color:%9; color:white; border:none;
            border-radius:6px; padding:5px 14px; }
        QPushButton { background-color:%2; border:1px solid %5; border-radius:6px;
            padding:5px 14px; color:%1; }
        QPushButton:hover   { border-color:%3; color:%3; background-color:%6; }
        QPushButton:pressed { background-color:%5; color:%1; }
        QPushButton:disabled { color:%4; border-color:%5; }
        QPushButton#chip { background-color:%2; border:1px solid %5; border-radius:13px;
            padding:3px 14px; color:%4; font-size:12px; font-weight:500; min-height:26px; }
        QPushButton#chip:checked { background-color:%3; border-color:%3; color:white; font-weight:600; }
        QPushButton#chip:hover:!checked { border-color:%3; color:%1; background-color:%6; }
        QPushButton#chip:pressed { background-color:%5; }
        QPushButton#reload { background-color:%2; border:1px solid %5; border-radius:6px;
            font-size:18px; color:%4; padding:0; min-width:40px; min-height:40px; }
        QPushButton#reload:hover   { border-color:%3; color:%3; background-color:%6; }
        QPushButton#reload:pressed { background-color:%5; }
    )").arg(p.txt, p.surf, p.acc, p.sub, p.brd, p.hov,
            p.accHover, p.accPressed, p.neg);

    // Bloco separado para #danger:hover / #danger:pressed (já consumimos os 9 args).
    return base + QStringLiteral(R"(
        QPushButton#danger:hover   { background-color:%1; }
        QPushButton#danger:pressed { background-color:%2; }
    )").arg(p.negHover, p.negPressed);
}

static QString qssToolButtons(const PaletaQss& p)
{
    // Args usados: %1=txt %2=surf %3=acc %4=brd %5=hov
    return QStringLiteral(R"(
        QWidget#splashSearch { background-color:rgba(255,255,255,210); border:none; border-radius:26px; }
        QWidget#splashSearch QLineEdit { color:#232629; selection-background-color:%3;
            border:none; background:transparent; }
        QToolButton#themeBtn { border:none; padding:4px; border-radius:4px;
            min-width:36px; min-height:36px; background:transparent; }
        QToolButton#themeBtn:hover   { background-color:%5; }
        QToolButton#themeBtn:pressed { background-color:%4; }
        QToolButton#novaAba { background-color:%2; border:1px solid %4; border-radius:4px;
            padding:2px; font-size:18px; font-weight:bold; color:%1;
            min-width:30px; min-height:30px; }
        QToolButton#novaAba:hover   { border-color:%3; color:%3; background-color:%5; }
        QToolButton#novaAba:pressed { background-color:%4; }
    )").arg(p.txt, p.surf, p.acc, p.brd, p.hov);
}

static QString qssEntradas(const PaletaQss& p)
{
    // Args usados: %1=txt %2=surf %3=acc %4=brd
    return QStringLiteral(R"(
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QDateEdit {
            background-color:%2; border:1px solid %4; border-radius:6px;
            padding:5px 8px; color:%1; selection-background-color:%3; }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QComboBox:focus, QDateEdit:focus { border-color:%3; }
        QComboBox::drop-down { border:none; width:20px; }
        QComboBox::down-arrow { width:10px; height:10px; }
        QComboBox QAbstractItemView { background:%2; border:1px solid %4;
            selection-background-color:%3; selection-color:white; }
        QCheckBox { color:%1; spacing:6px; }
        QCheckBox::indicator { width:14px; height:14px; }
    )").arg(p.txt, p.surf, p.acc, p.brd);
}

static QString qssTabelaEAbas(const PaletaQss& p)
{
    // Todos os 9 args do "core" são usados: txt bg surf acc sub neg brd alt hov
    return QStringLiteral(R"(
        QTableWidget { background-color:%3; alternate-background-color:%8;
            gridline-color:%7; border:1px solid %7; border-radius:0px; }
        QTableWidget::item { padding:4px 8px; min-height:34px; border:none; }
        QTableWidget::item:selected { background-color:%4; color:white; }
        QHeaderView { background-color:%2; }
        QHeaderView::section { background-color:%2; border:none;
            border-right:1px solid %7; border-bottom:2px solid %4;
            padding:6px 8px; font-weight:600; color:%1; font-size:12px; }
        QHeaderView::section:hover { color:%4; }
        QLabel#titulo    { font-size:16px; font-weight:600; }
        QLabel#subtitulo { font-size:12px; color:%5; }
        QLabel#erro      { font-size:12px; color:%6; }
        QStatusBar { background-color:%2; color:%5; border-top:1px solid %7; }
        QTabWidget::pane { background-color:%2; border:1px solid %7; border-top:none; }
        QTabBar::tab { background-color:%2; color:%5; padding:7px 20px; border:1px solid %7;
            border-bottom:none; border-top-left-radius:5px; border-top-right-radius:5px; margin-right:2px; }
        QTabBar::tab:selected { background-color:%2; color:%1; border-top:2px solid %4; margin-top:-1px; }
        QTabBar::tab:hover:!selected { background-color:%9; color:%1; }
        QTabBar::close-button:hover { background:%6; border-radius:3px; }
    )").arg(p.txt, p.bg, p.surf, p.acc, p.sub, p.neg, p.brd, p.alt, p.hov);
}

static QString qssExtras(const PaletaQss& p)
{
    // Args usados: %1=bg %2=sub %3=brd
    return QStringLiteral(R"(
        QScrollBar:vertical   { background:%1; width:8px;  margin:0; }
        QScrollBar:horizontal { background:%1; height:8px; margin:0; }
        QScrollBar::handle:vertical   { background:%3; border-radius:4px; min-height:20px; }
        QScrollBar::handle:horizontal { background:%3; border-radius:4px; min-width:20px; }
        QScrollBar::handle:hover { background:%2; }
        QScrollBar::add-line, QScrollBar::sub-line { height:0; width:0; }
        QGroupBox { border:1px solid %3; border-radius:6px; margin-top:1.2em; padding-top:8px; }
        QGroupBox::title { subcontrol-origin:margin; subcontrol-position:top left;
            padding:0 6px; color:%2; font-size:11px; font-weight:600; }
        QDialogButtonBox QPushButton { min-width:80px; }
    )").arg(p.bg, p.sub, p.brd);
}

QString carregarTemplate()
{
    inicializarRecursos();
    QFile f(QStringLiteral(":/temas/breeze.qss.in"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qFatal("F32: nao foi possivel abrir :/temas/breeze.qss.in — "
               "recurso ausente ou .qrc nao registrado.");
    }
    return QString::fromUtf8(f.readAll());
}

QString substituirTokens(const QString& template_qss)
{
    QString r = template_qss;
    r.replace(QStringLiteral("@TEXTO@"),            texto());
    r.replace(QStringLiteral("@SUBTEXTO@"),         subTexto());
    r.replace(QStringLiteral("@FUNDO@"),            fundo());
    r.replace(QStringLiteral("@SUPERFICIE@"),       superficie());
    r.replace(QStringLiteral("@ALTERNADA@"),        alternada());
    r.replace(QStringLiteral("@BORDA@"),            borda());
    r.replace(QStringLiteral("@ACENTO_HOVER@"),     Cor::AcentoHover);
    r.replace(QStringLiteral("@ACENTO_PRESSED@"),   Cor::AcentoPressed);
    r.replace(QStringLiteral("@ACENTO@"),           acento());
    r.replace(QStringLiteral("@HOVER@"),            hover());
    r.replace(QStringLiteral("@POSITIVO@"),         positivo());
    r.replace(QStringLiteral("@NEGATIVO_HOVER@"),   Cor::NegativoHover);
    r.replace(QStringLiteral("@NEGATIVO_PRESSED@"), Cor::NegativoPressed);
    r.replace(QStringLiteral("@NEGATIVO@"),         negativo());
    r.replace(QStringLiteral("@AVISO@"),            aviso());
    r.replace(QStringLiteral("@BRANCO@"),           branco());
    r.replace(QStringLiteral("@FOCUS_HALO@"),       focusHalo());
    return r;
}

QString gerarQss()
{
    const bool esc = eEscuro();
    const PaletaQss p {
        /*txt*/  esc ? Cor::TextoEscuro      : Cor::TextoClaro,
        /*bg*/   esc ? Cor::FundoEscuro      : Cor::FundoClaro,
        /*surf*/ esc ? Cor::SuperficieEscuro : Cor::SuperficieClaro,
        /*acc*/  esc ? Cor::AcentoEscuro     : Cor::AcentoClaro,
        /*sub*/  esc ? Cor::SubTextoEscuro   : Cor::SubTextoClaro,
        /*neg*/  esc ? Cor::NegativoEscuro   : Cor::NegativoClaro,
        /*brd*/  esc ? Cor::BordaEscuro      : Cor::BordaClaro,
        /*alt*/  esc ? QStringLiteral("#232629") : QStringLiteral("#F5F5F5"),
        /*hov*/  esc ? QStringLiteral("#3B4045") : QStringLiteral("#D0E9F6"),
        /*accHover*/   Cor::AcentoHover,
        /*accPressed*/ Cor::AcentoPressed,
        /*negHover*/   Cor::NegativoHover,
        /*negPressed*/ Cor::NegativoPressed,
    };
    return qssGlobal(p) + qssBotoes(p) + qssToolButtons(p)
         + qssEntradas(p) + qssTabelaEAbas(p) + qssExtras(p);
}

// ── Geração do QPalette ───────────────────────────────────────────────────────
static QPalette gerarPaleta()
{
    const bool esc = eEscuro();

    const QColor bg   = esc ? QColor(QStringLiteral("#31363B")) : QColor(QStringLiteral("#EFF0F1"));
    const QColor surf = esc ? QColor(QStringLiteral("#1B1E20")) : QColor(QStringLiteral("#FFFFFF"));
    const QColor alt  = esc ? QColor(QStringLiteral("#232629")) : QColor(QStringLiteral("#F5F5F5"));
    const QColor txt  = esc ? QColor(QStringLiteral("#EFF0F1")) : QColor(QStringLiteral("#232629"));
    const QColor sub  = QColor(QStringLiteral("#7F8C8D"));
    const QColor acc  = QColor(QStringLiteral("#3DAEE9"));

    QPalette pal;
    pal.setColor(QPalette::Window,          bg);
    pal.setColor(QPalette::WindowText,      txt);
    pal.setColor(QPalette::Base,            surf);
    pal.setColor(QPalette::AlternateBase,   alt);
    pal.setColor(QPalette::Text,            txt);
    pal.setColor(QPalette::Button,          bg);
    pal.setColor(QPalette::ButtonText,      txt);
    pal.setColor(QPalette::Highlight,       acc);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::Link,            acc);
    pal.setColor(QPalette::LinkVisited,     acc);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, sub);
    pal.setColor(QPalette::Disabled, QPalette::Text,       sub);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, sub);

    return pal;
}

// ── NoFocusStyle ──────────────────────────────────────────────────────────────
class SemFocusStyle : public QProxyStyle {
public:
    using QProxyStyle::QProxyStyle;
    void drawPrimitive(QStyle::PrimitiveElement pe,
                       const QStyleOption* opt,
                       QPainter* p,
                       const QWidget* w = nullptr) const override
    {
        if (pe == QStyle::PE_FrameFocusRect) return;
        QProxyStyle::drawPrimitive(pe, opt, p, w);
    }
};

// ── Helpers de serialização do modo ──────────────────────────────────────────
namespace {
QString modoParaString(ModoTema m) {
    switch (m) {
        case ModoTema::Claro:  return QStringLiteral("claro");
        case ModoTema::Escuro: return QStringLiteral("escuro");
        case ModoTema::Auto:
        default:               return QStringLiteral("auto");
    }
}

ModoTema modoDeString(const QString& s) {
    if (s == QStringLiteral("claro"))  return ModoTema::Claro;
    if (s == QStringLiteral("escuro")) return ModoTema::Escuro;
    return ModoTema::Auto;
}
} // anon

// ── API pública ───────────────────────────────────────────────────────────────
void definirModo(ModoTema modo)
{
    if (modo == g_modo) return;          // idempotência (B4 do design)
    g_modo = modo;
    QSettings().setValue(cfg::APARENCIA_MODO, modoParaString(modo));
    QApplication::setPalette(gerarPaleta());
    qApp->setStyleSheet(gerarQss());
    emit Notificador::instancia().modoMudou(modo);
}

void aplicar()
{
    g_modo = modoDeString(
        QSettings().value(cfg::APARENCIA_MODO, QStringLiteral("auto")).toString()
    );

    QApplication::setStyle(
        new SemFocusStyle(QStyleFactory::create(QStringLiteral("Fusion"))));

    QApplication::setPalette(gerarPaleta());

    QFontDatabase::addApplicationFont(QStringLiteral(":/fontes/Inter-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fontes/Inter-Medium.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fontes/Inter-SemiBold.ttf"));

    QFont fonte(QStringLiteral("Inter"), 13);
    QApplication::setFont(fonte);

    qApp->setStyleSheet(gerarQss());

    // Re-aplica quando o SO muda o esquema de cores (só relevante no modo Auto)
    QObject::connect(
        QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
        qApp, [](Qt::ColorScheme) {
            if (g_modo == ModoTema::Auto) {
                QApplication::setPalette(gerarPaleta());
                qApp->setStyleSheet(gerarQss());
            }
        }
    );
}

} // namespace tema
