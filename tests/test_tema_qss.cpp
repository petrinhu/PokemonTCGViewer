// N13 — `tema::gerarQss()` não pode emitir warnings de QString::arg.
// N14 — feedback visual: pseudo-classes :hover / :pressed / :checked
//       precisam estar presentes nos seletores principais (#primary, #danger,
//       #chip) e usar background distinto do estado normal para que o clique
//       seja perceptível.

#include "apresentacao/tema/tema.h"

#include <QTest>
#include <QObject>
#include <QStringList>
#include <QString>
#include <QtGlobal>

namespace {

// Captura warnings emitidos durante uma invocação. RAII.
class CapturadorWarnings {
public:
    CapturadorWarnings() {
        s_buffer.clear();
        m_anterior = qInstallMessageHandler(handler);
    }
    ~CapturadorWarnings() { qInstallMessageHandler(m_anterior); }

    static QStringList warnings() { return s_buffer; }

private:
    QtMessageHandler m_anterior;
    static inline QStringList s_buffer;

    static void handler(QtMsgType tipo, const QMessageLogContext&,
                        const QString& msg)
    {
        if (tipo == QtWarningMsg) s_buffer.append(msg);
    }
};

} // anon

class TestTemaQss : public QObject {
    Q_OBJECT
private slots:
    // N13 RED — gerarQss() não pode produzir "QString::arg: ... argument(s) missing"
    void gerarQss_naoEmiteWarningArgumentMissing();

    // N14 RED — botões #primary precisam de :hover e :pressed com background
    // distinto do background do estado normal.
    void gerarQss_primary_temHoverEPressedDistintos();

    // N14 RED — botões #danger precisam de :hover e :pressed com background
    // distinto do estado normal.
    void gerarQss_danger_temHoverEPressedDistintos();
};

void TestTemaQss::gerarQss_naoEmiteWarningArgumentMissing()
{
    CapturadorWarnings cap;
    const QString qss = tema::gerarQss();
    Q_UNUSED(qss);

    QStringList sobre_arg;
    for (const auto& w : cap.warnings())
        if (w.contains("QString::arg") && w.contains("missing"))
            sobre_arg.append(w);

    QVERIFY2(sobre_arg.isEmpty(),
        qPrintable(QStringLiteral("warnings 'argument(s) missing' detectados:\n  ")
            + sobre_arg.join("\n  ")));
}

// Valida que num seletor `#X:pseudo` o background-color difere do
// background-color do estado normal `#X` (sem pseudo).
namespace {
QString backgroundDe(const QString& qss, const QString& seletor)
{
    // Procura o bloco `{seletor} ... { ... background-color: COR ... ; ... }`.
    static const QRegularExpression escapaSeletor(R"([\^\$\.\|\?\*\+\(\)\[\]\{\}])");
    QString sel = seletor;
    sel.replace(escapaSeletor, R"(\\\0)");
    const QRegularExpression re(sel + R"(\s*\{[^}]*?background-color\s*:\s*([^;}]+))");
    const auto m = re.match(qss);
    return m.hasMatch() ? m.captured(1).trimmed() : QString();
}
} // anon

void TestTemaQss::gerarQss_primary_temHoverEPressedDistintos()
{
    const QString qss = tema::gerarQss();
    const QString normal  = backgroundDe(qss, "QPushButton#primary");
    const QString hover   = backgroundDe(qss, "QPushButton#primary:hover");
    const QString pressed = backgroundDe(qss, "QPushButton#primary:pressed");

    QVERIFY2(!normal.isEmpty(),  "QPushButton#primary sem background-color");
    QVERIFY2(!hover.isEmpty(),   "QPushButton#primary:hover sem background-color");
    QVERIFY2(!pressed.isEmpty(), "QPushButton#primary:pressed sem background-color");
    QVERIFY2(hover != normal,
        qPrintable("primary:hover (" + hover + ") deve diferir do normal (" + normal + ")"));
    QVERIFY2(pressed != normal,
        qPrintable("primary:pressed (" + pressed + ") deve diferir do normal (" + normal + ")"));
}

void TestTemaQss::gerarQss_danger_temHoverEPressedDistintos()
{
    const QString qss = tema::gerarQss();
    const QString normal  = backgroundDe(qss, "QPushButton#danger");
    const QString hover   = backgroundDe(qss, "QPushButton#danger:hover");
    const QString pressed = backgroundDe(qss, "QPushButton#danger:pressed");

    QVERIFY2(!normal.isEmpty(),  "QPushButton#danger sem background-color");
    QVERIFY2(!hover.isEmpty(),   "QPushButton#danger:hover sem background-color");
    QVERIFY2(!pressed.isEmpty(), "QPushButton#danger:pressed sem background-color");
    QVERIFY2(hover != normal,
        qPrintable("danger:hover (" + hover + ") deve diferir do normal (" + normal + ")"));
    QVERIFY2(pressed != normal,
        qPrintable("danger:pressed (" + pressed + ") deve diferir do normal (" + normal + ")"));
}

QTEST_APPLESS_MAIN(TestTemaQss)
#include "test_tema_qss.moc"
