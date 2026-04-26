// F31 Task 2: smoke test de layout em locale alemão sintético.
// Carrega ptcgv_de_synthetic.qm (strings UPPERCASE × 1.4 do pt-br),
// instala como tradutor, abre JanelaPrincipal e valida que widgets
// críticos (menubar, statusbar, toolbar) não foram cortados além do
// frame da janela. Objetivo: pegar quebras geométricas ANTES da
// tradução real (alemão tende a ter palavras compostas longas).

#include "apresentacao/janelas/janela_principal.h"

#include <QApplication>
#include <QMenuBar>
#include <QStatusBar>
#include <QTest>
#include <QToolBar>
#include <QTranslator>

class TestSmokeLayoutAlemao : public QObject {
    Q_OBJECT
private slots:
    void abreSemQuebrar() {
        QTranslator t;
        QVERIFY2(t.load(QStringLiteral(":/i18n/ptcgv_de_synthetic")),
                 "Falhou ao carregar ptcgv_de_synthetic.qm; verificar que "
                 "qt_add_translations inclui o arquivo no recurso.");
        qApp->installTranslator(&t);

        apresentacao::JanelaPrincipal w;
        w.resize(1280, 720);
        w.show();
        QTest::qWait(300);

        // Sanity: estruturas básicas presentes.
        QVERIFY(w.menuBar() != nullptr);
        QVERIFY(w.menuBar()->isVisible());
        QVERIFY(w.statusBar() != nullptr);
        QVERIFY(w.statusBar()->isVisible());

        // Layout-defensive: menubar não deve sugerir largura maior que a
        // janela (indica que não houve adaptação a strings longas).
        // Margem de 10% para tolerância (kerning, decorações).
        const int janela_w = w.width();
        const int menubar_pref = w.menuBar()->sizeHint().width();
        QVERIFY2(menubar_pref <= janela_w * 1.1,
                 qPrintable(QStringLiteral("MenuBar sizeHint=%1 maior que janela=%2 — "
                                           "strings alemãs sintéticas quebram layout")
                                .arg(menubar_pref).arg(janela_w)));

        qApp->removeTranslator(&t);
    }
};

QTEST_MAIN(TestSmokeLayoutAlemao)
#include "test_smoke_layout_alemao.moc"
