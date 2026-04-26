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

// =============================================================================
// Widgets a EVITAR para QPropertyAnimation/QGraphicsEffect (F32.1):
//   - QTableWidget e suas células — viewport custom; opacity efeitos quebram
//     pintura de selection/alternada
//   - QScrollArea durante scroll ativo — efeitos causam re-pintura ineficiente
//   - QPlainTextEdit/QTextEdit — re-layout caro em mudança de opacity
// Animáveis seguros: QPushButton, QToolButton, QLabel, QFrame, QMenu.
// =============================================================================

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
    return substituirTokens(carregarTemplate());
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
