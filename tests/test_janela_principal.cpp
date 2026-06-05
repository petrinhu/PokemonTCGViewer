// AUD-QA-6 (smoke do F39) + AUD-QA-5 (atalhos globais do F42).
// JanelaPrincipal é composition root (constrói DB/HTTP/repos internamente).
// QStandardPaths::setTestModeEnabled isola o banco (AppDataLocation -> temp),
// então a janela pode ser construída sem tocar os dados reais do usuário.

#include "apresentacao/janelas/janela_principal.h"

#include <QtTest>
#include <QStandardPaths>
#include <QMenuBar>
#include <QStatusBar>
#include <QStackedWidget>
#include <QLabel>
#include <QAction>
#include <QShortcut>
#include <QKeySequence>
#include <QList>

class TestJanelaPrincipal : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        // Redireciona config/dados para caminhos de teste (isola o SQLite real).
        QStandardPaths::setTestModeEnabled(true);
    }

    // AUD-QA-6: o refactor F39 (QMenuBar/QStatusBar/QStackedWidget) constrói sem crashar.
    void construcaoF39NaoCrasha() {
        apresentacao::JanelaPrincipal jp;
        QVERIFY2(jp.menuBar() != nullptr, "QMenuBar ausente");
        QVERIFY2(!jp.menuBar()->actions().isEmpty(), "menu bar sem menus");
        QVERIFY2(jp.statusBar() != nullptr, "QStatusBar ausente");
        // F39: navegação central via QStackedWidget.
        QVERIFY2(jp.findChild<QStackedWidget*>() != nullptr, "QStackedWidget central ausente");
        // F39 fase 2: status bar com fatias (labels permanentes).
        QVERIFY2(jp.statusBar()->findChildren<QLabel*>().size() >= 3,
                 "status bar sem as fatias esperadas");
    }

    // AUD-QA-5: atalhos globais do F42 registrados (regressão se removidos/alterados).
    void atalhosGlobaisF42Registrados() {
        apresentacao::JanelaPrincipal jp;

        QList<QKeySequence> seqs;
        for (auto* a : jp.findChildren<QAction*>())
            if (!a->shortcut().isEmpty()) seqs << a->shortcut();
        for (auto* s : jp.findChildren<QShortcut*>())
            seqs << s->key();

        // Ctrl+W é definido via QKeySequence::Close (StandardKey) — comparar igual.
        QVERIFY2(seqs.contains(QKeySequence(QKeySequence::Close)),
                 "atalho global Ctrl+W/Close (fechar aba) ausente");
        QVERIFY2(seqs.contains(QKeySequence(QStringLiteral("Ctrl+Shift+A"))),
                 "atalho global Ctrl+Shift+A (Sobre) ausente");
        QVERIFY2(seqs.contains(QKeySequence(QStringLiteral("Ctrl+Shift+T"))),
                 "atalho global Ctrl+Shift+T (ciclar tema) ausente");
        QVERIFY2(seqs.contains(QKeySequence(QStringLiteral("Ctrl+Shift+L"))),
                 "atalho global Ctrl+Shift+L (menu idioma) ausente");
    }
};

QTEST_MAIN(TestJanelaPrincipal)
#include "test_janela_principal.moc"
