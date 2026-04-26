// F34.2 — TDD: DialogoBuscaAvancada gera CriteriosBusca correto
// a partir do form e emite sinal aplicar() ao confirmar.

#include "apresentacao/dialogos/dialogo_busca_avancada.h"

#include <QTest>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>

namespace {

QCheckBox* checkboxPorTexto(QWidget* raiz, const QString& texto)
{
    for (QCheckBox* c : raiz->findChildren<QCheckBox*>())
        if (c->text() == texto) return c;
    return nullptr;
}

} // anon

class TestDialogoBuscaAvancada : public QObject {
    Q_OBJECT
private slots:
    void aplicar_emiteSupertiposMarcados();
    void limpar_zeraTodosCampos();
    void subtipoPokemon_disponivelApenasComTipoPokemon();
    void tipoElemental_dependeDePokemon();
    void rotacaoStandard_preencheJanelaCalculada();
    void rotacaoPersonalizado_aceitaMarcasManuais();
    void hp_geraOperadorEValor();
    void temHabilidade_radioMarcado();
};

void TestDialogoBuscaAvancada::aplicar_emiteSupertiposMarcados()
{
    apresentacao::DialogoBuscaAvancada dlg;
    checkboxPorTexto(&dlg, "Pokémon")->setChecked(true);
    checkboxPorTexto(&dlg, "Energia")->setChecked(true);

    dominio::CriteriosBusca recebido;
    QObject::connect(&dlg, &apresentacao::DialogoBuscaAvancada::aplicar,
        [&](const dominio::CriteriosBusca& c) { recebido = c; });

    dlg.onAplicar();
    QCOMPARE(recebido.supertipos, QStringList({"Pokémon", "Energy"}));
}

void TestDialogoBuscaAvancada::limpar_zeraTodosCampos()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* p = checkboxPorTexto(&dlg, "Pokémon");
    p->setChecked(true);
    auto* chip_ex = dlg.findChild<QPushButton*>("subtipo_ex");
    chip_ex->setChecked(true);

    dlg.onLimpar();
    QVERIFY(!p->isChecked());
    QVERIFY(!chip_ex->isChecked());
    auto crit = dlg.criteriosAtuais();
    QVERIFY(crit.supertipos.isEmpty());
    QVERIFY(crit.subtipos_pokemon.isEmpty());
}

void TestDialogoBuscaAvancada::subtipoPokemon_disponivelApenasComTipoPokemon()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* chip_ex = dlg.findChild<QPushButton*>("subtipo_ex");
    QVERIFY(chip_ex);
    QVERIFY(!chip_ex->isEnabled());

    checkboxPorTexto(&dlg, "Pokémon")->setChecked(true);
    QVERIFY(chip_ex->isEnabled());
}

void TestDialogoBuscaAvancada::tipoElemental_dependeDePokemon()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* fire = dlg.findChild<QPushButton*>("tipo_fire");
    QVERIFY(fire);
    QVERIFY(!fire->isEnabled());

    checkboxPorTexto(&dlg, "Pokémon")->setChecked(true);
    QVERIFY(fire->isEnabled());

    fire->setChecked(true);
    QCOMPARE(dlg.criteriosAtuais().tipos_elementais, QStringList({"Fire"}));
}

void TestDialogoBuscaAvancada::rotacaoStandard_preencheJanelaCalculada()
{
    QSettings s;
    s.setValue("rotacao/atual", "J");
    s.setValue("rotacao/anteriores", 2);

    apresentacao::DialogoBuscaAvancada dlg;
    auto* radio = dlg.findChild<QRadioButton*>("rot_standard");
    QVERIFY(radio);
    QVERIFY(radio->isChecked());

    auto crit = dlg.criteriosAtuais();
    QCOMPARE(crit.formato, dominio::FormatoRotacao::StandardAtual);
    QCOMPARE(crit.marcas_regulacao, QStringList({"H","I","J"}));
}

void TestDialogoBuscaAvancada::rotacaoPersonalizado_aceitaMarcasManuais()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* radio = dlg.findChild<QRadioButton*>("rot_personalizado");
    radio->setChecked(true);
    auto* chipH = dlg.findChild<QPushButton*>("rot_letra_H");
    auto* chipI = dlg.findChild<QPushButton*>("rot_letra_I");
    QVERIFY(chipH);
    QVERIFY(chipI);
    QVERIFY(chipH->isEnabled());
    chipH->setChecked(true);
    chipI->setChecked(true);

    auto crit = dlg.criteriosAtuais();
    QCOMPARE(crit.formato, dominio::FormatoRotacao::Personalizado);
    QCOMPARE(crit.marcas_regulacao, QStringList({"H","I"}));
}

void TestDialogoBuscaAvancada::hp_geraOperadorEValor()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* combo = dlg.findChild<QComboBox*>("hp_operador");
    auto* spin  = dlg.findChild<QSpinBox*>("hp_valor");
    QVERIFY(combo);
    QVERIFY(spin);
    combo->setCurrentIndex(0);   // MaiorOuIgual
    spin->setValue(200);

    auto c = dlg.criteriosAtuais();
    QCOMPARE(c.hp_operador, dominio::OperadorHp::MaiorOuIgual);
    QCOMPARE(c.hp_valor, 200);
}

void TestDialogoBuscaAvancada::temHabilidade_radioMarcado()
{
    apresentacao::DialogoBuscaAvancada dlg;
    auto* hab_tem = dlg.findChild<QRadioButton*>("hab_tem");
    QVERIFY(hab_tem);
    hab_tem->setChecked(true);

    QCOMPARE(dlg.criteriosAtuais().tem_habilidade,
             dominio::FiltroHabilidade::Tem);
}

QTEST_MAIN(TestDialogoBuscaAvancada)
#include "test_dialogo_busca_avancada.moc"
