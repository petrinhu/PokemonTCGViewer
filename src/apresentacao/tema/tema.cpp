#include "tema.h"

#include <QApplication>
#include <QFontDatabase>
#include <QPainter>
#include <QProxyStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QPalette>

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

    // Breeze Dark
    const QString FundoEscuro      = QStringLiteral("#31363B");
    const QString SuperficieEscuro = QStringLiteral("#1B1E20");
    const QString BordaEscuro      = QStringLiteral("#575B5F");
    const QString TextoEscuro      = QStringLiteral("#EFF0F1");
    const QString SubTextoEscuro   = QStringLiteral("#7F8C8D");
    const QString AcentoEscuro     = QStringLiteral("#3DAEE9");
    const QString PositivoEscuro   = QStringLiteral("#27AE60");
    const QString NegativoEscuro   = QStringLiteral("#DA4453");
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
QString branco()    { return QStringLiteral("#ffffff"); }

// ── Geração do QSS ───────────────────────────────────────────────────────────
static QString gerarQss()
{
    const bool esc = eEscuro();
    const QString bg   = esc ? Cor::FundoEscuro      : Cor::FundoClaro;
    const QString surf = esc ? Cor::SuperficieEscuro : Cor::SuperficieClaro;
    const QString brd  = esc ? Cor::BordaEscuro      : Cor::BordaClaro;
    const QString acc  = esc ? Cor::AcentoEscuro     : Cor::AcentoClaro;
    const QString txt  = esc ? Cor::TextoEscuro      : Cor::TextoClaro;
    const QString sub  = esc ? Cor::SubTextoEscuro   : Cor::SubTextoClaro;
    const QString neg  = esc ? Cor::NegativoEscuro   : Cor::NegativoClaro;
    const QString alt  = esc ? QStringLiteral("#232629") : QStringLiteral("#F5F5F5");
    const QString hov  = esc ? QStringLiteral("#3B4045") : QStringLiteral("#D0E9F6");

    // %1=txt  %2=bg  %3=surf  %4=acc  %5=sub  %6=neg  %7=brd  %8=alt  %9=hov
    QString qss = QStringLiteral(R"(
        /* ── Base ── */
        QWidget {
            font-family: "Inter";
            font-size: 13px;
            color: %1;
            background-color: %2;
            outline: 0;
        }
        QMainWindow, QDialog {
            background-color: %2;
        }
        /* ── Menu bar ── */
        QMenuBar {
            background-color: %2;
            border-bottom: 1px solid %7;
            padding: 1px 0;
        }
        QMenuBar::item {
            padding: 4px 10px;
            background: transparent;
            border-radius: 4px;
        }
        QMenuBar::item:selected { background-color: %9; }
        QMenuBar::item:pressed  { background-color: %7; }
        /* ── Menus ── */
        QMenu {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 6px;
            padding: 4px 0;
        }
        QMenu::item {
            padding: 5px 28px 5px 16px;
            border-radius: 4px;
            margin: 1px 4px;
        }
        QMenu::item:selected { background-color: %4; color: white; }
        QMenu::item:disabled { color: %5; }
        QMenu::separator { height: 1px; background: %7; margin: 3px 8px; }
        QMenu::indicator { width: 14px; height: 14px; }
        /* ── Frames / surfaces nomeados ── */
        QFrame#surface {
            background-color: %3;
            border-radius: 8px;
            border: 1px solid %7;
        }
        QFrame#separador {
            background-color: %7;
            border: none;
            min-height: 1px;
            max-height: 1px;
        }
        /* ── ScrollArea ── */
        QScrollArea { border: none; }
        /* ── Botões ── */
        QPushButton#primary {
            background-color: %4;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 6px 18px;
            font-weight: 500;
        }
        QPushButton#primary:hover   { background-color: %4; }
        QPushButton#primary:pressed { background-color: %4; }
        QPushButton#danger {
            background-color: %6;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 5px 14px;
        }
        QPushButton#danger:hover   { background-color: %6; }
        QPushButton#danger:pressed { background-color: %6; }
        QPushButton {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 6px;
            padding: 5px 14px;
            color: %1;
        }
        QPushButton:hover   { border-color: %4; color: %4; }
        QPushButton:pressed { background-color: %9; }
        QPushButton:disabled { color: %5; border-color: %7; }
        /* ── Chips de filtro ── */
        QPushButton#chip {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 13px;
            padding: 3px 14px;
            color: %5;
            font-size: 12px;
            font-weight: 500;
            min-height: 26px;
        }
        QPushButton#chip:checked {
            background-color: %4;
            border-color: %4;
            color: white;
            font-weight: 600;
        }
        QPushButton#chip:hover:!checked { border-color: %4; color: %1; }
        QPushButton#chip:pressed { background-color: %9; }
        /* ── Botão reload ── */
        QPushButton#reload {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 6px;
            font-size: 18px;
            color: %5;
            padding: 0;
            min-width: 40px;
            min-height: 40px;
        }
        QPushButton#reload:hover   { border-color: %4; color: %4; }
        QPushButton#reload:pressed { background-color: %9; }
        /* ── Barra de busca da tela inicial ── */
        QWidget#splashSearch {
            background-color: rgba(255,255,255,210);
            border: none;
            border-radius: 26px;
        }
        QWidget#splashSearch QLineEdit {
            color: #232629;
            selection-background-color: %4;
            border: none;
            background: transparent;
        }
        /* ── Botão de tema ── */
        QToolButton#themeBtn {
            border: none;
            padding: 4px;
            border-radius: 4px;
            min-width: 36px;
            min-height: 36px;
            background: transparent;
        }
        QToolButton#themeBtn:hover   { background-color: %9; }
        QToolButton#themeBtn:pressed { background-color: %7; }
        /* ── Botão nova aba ── */
        QToolButton#novaAba {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 4px;
            padding: 2px;
            font-size: 18px;
            font-weight: bold;
            color: %1;
            min-width: 30px;
            min-height: 30px;
        }
        QToolButton#novaAba:hover   { border-color: %4; color: %4; }
        QToolButton#novaAba:pressed { background-color: %9; }
        /* ── Inputs ── */
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QDateEdit {
            background-color: %3;
            border: 1px solid %7;
            border-radius: 6px;
            padding: 5px 8px;
            color: %1;
            selection-background-color: %4;
        }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QComboBox:focus, QDateEdit:focus {
            border-color: %4;
        }
        QComboBox::drop-down { border: none; width: 20px; }
        QComboBox::down-arrow { width: 10px; height: 10px; }
        QComboBox QAbstractItemView {
            background: %3;
            border: 1px solid %7;
            selection-background-color: %4;
            selection-color: white;
        }
        /* ── CheckBox ── */
        QCheckBox {
            color: %1;
            spacing: 6px;
        }
        QCheckBox::indicator { width: 14px; height: 14px; }
        /* ── Tabela ── */
        QTableWidget {
            background-color: %3;
            alternate-background-color: %8;
            gridline-color: %7;
            border: 1px solid %7;
            border-radius: 0px;
        }
        QTableWidget::item {
            padding: 4px 8px;
            min-height: 34px;
            border: none;
        }
        QTableWidget::item:selected {
            background-color: %4;
            color: white;
        }
        QHeaderView { background-color: %2; }
        QHeaderView::section {
            background-color: %2;
            border: none;
            border-right: 1px solid %7;
            border-bottom: 2px solid %4;
            padding: 6px 8px;
            font-weight: 600;
            color: %1;
            font-size: 12px;
        }
        QHeaderView::section:hover { color: %4; }
        /* ── Labels nomeados ── */
        QLabel#titulo   { font-size: 16px; font-weight: 600; }
        QLabel#subtitulo { font-size: 12px; color: %5; }
        QLabel#erro     { font-size: 12px; color: %6; }
        /* ── Status bar ── */
        QStatusBar { background-color: %2; color: %5; border-top: 1px solid %7; }
        /* ── Abas ── */
        QTabWidget::pane {
            background-color: %2;
            border: 1px solid %7;
            border-top: none;
        }
        QTabBar::tab {
            background-color: %2;
            color: %5;
            padding: 7px 20px;
            border: 1px solid %7;
            border-bottom: none;
            border-top-left-radius: 5px;
            border-top-right-radius: 5px;
            margin-right: 2px;
        }
        QTabBar::tab:selected {
            background-color: %2;
            color: %1;
            border-top: 2px solid %4;
            margin-top: -1px;
        }
        QTabBar::tab:hover:!selected { background-color: %9; color: %1; }
        QTabBar::close-button:hover { background: %6; border-radius: 3px; }
        /* ── Scroll bars ── */
        QScrollBar:vertical   { background: %2; width: 8px;  margin: 0; }
        QScrollBar:horizontal { background: %2; height: 8px; margin: 0; }
        QScrollBar::handle:vertical   { background: %7; border-radius: 4px; min-height: 20px; }
        QScrollBar::handle:horizontal { background: %7; border-radius: 4px; min-width:  20px; }
        QScrollBar::handle:hover { background: %5; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
        /* ── GroupBox ── */
        QGroupBox {
            border: 1px solid %7;
            border-radius: 6px;
            margin-top: 1.2em;
            padding-top: 8px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 6px;
            color: %5;
            font-size: 11px;
            font-weight: 600;
        }
        /* ── Caixas de diálogo ── */
        QDialogButtonBox QPushButton { min-width: 80px; }
    )")
    .arg(txt, bg, surf, acc, sub, neg, brd, alt, hov);

    return qss;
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

// ── API pública ───────────────────────────────────────────────────────────────
void definirModo(ModoTema modo)
{
    g_modo = modo;
    QApplication::setPalette(gerarPaleta());
    qApp->setStyleSheet(gerarQss());
}

void aplicar()
{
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
