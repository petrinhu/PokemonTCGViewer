#include "apresentacao/widgets/dialogo_ajuda.h"

#include <QLineEdit>
#include <QRadioButton>
#include <QSettings>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QtTest>

using apresentacao::DialogoAjuda;

class TestDialogoAjudaV2 : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void boot_carregaArvoreERenderizaNoInicial();
    void trocarModo_recarregaHtmlAtual();
    void persistencia_modo_roundTrip();
    void buscar_ocultaNosNaoBatentes();
};

void TestDialogoAjudaV2::initTestCase()
{
    QCoreApplication::setOrganizationName("ptcgviewer-test");
    QCoreApplication::setApplicationName("PokemonTCGViewer-test");
    QSettings().clear();
}

void TestDialogoAjudaV2::boot_carregaArvoreERenderizaNoInicial()
{
    QSettings().clear();
    DialogoAjuda dlg;
    QVERIFY(dlg.treeViewParaTeste()->topLevelItemCount() > 0);
    QVERIFY(!dlg.browserParaTeste()->toPlainText().isEmpty());
}

void TestDialogoAjudaV2::trocarModo_recarregaHtmlAtual()
{
    QSettings().clear();
    DialogoAjuda dlg;
    const QString antes = dlg.browserParaTeste()->toHtml();
    dlg.radioInfantilParaTeste()->setChecked(true);
    const QString depois = dlg.browserParaTeste()->toHtml();
    QVERIFY(antes != depois);
}

void TestDialogoAjudaV2::persistencia_modo_roundTrip()
{
    QSettings().clear();
    {
        DialogoAjuda dlg1;
        dlg1.radioInfantilParaTeste()->setChecked(true);
    }
    {
        DialogoAjuda dlg2;
        QVERIFY(dlg2.radioInfantilParaTeste()->isChecked());
    }
    QSettings().clear();
}

void TestDialogoAjudaV2::buscar_ocultaNosNaoBatentes()
{
    QSettings().clear();
    DialogoAjuda dlg;
    auto* arvore = dlg.treeViewParaTeste();
    int total_antes = 0;
    for (int i = 0; i < arvore->topLevelItemCount(); ++i)
        if (!arvore->topLevelItem(i)->isHidden()) ++total_antes;
    dlg.buscaParaTeste()->setText(QStringLiteral("atalhos"));
    int total_depois = 0;
    for (int i = 0; i < arvore->topLevelItemCount(); ++i)
        if (!arvore->topLevelItem(i)->isHidden()) ++total_depois;
    QVERIFY(total_depois < total_antes);
    QVERIFY(total_depois >= 1);
}

QTEST_MAIN(TestDialogoAjudaV2)
#include "test_dialogo_ajuda_v2.moc"
