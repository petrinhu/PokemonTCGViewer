#include "apresentacao/dialogos/dialogo_configuracoes.h"
#include "apresentacao/tema/tema.h"
#include "apresentacao/tema/notificador.h"
#include "dominio/interfaces/i_gerenciador_chaves.h"

#include <QTest>
#include <QObject>
#include <QSignalSpy>
#include <QRadioButton>

namespace {
class ChavesFake : public dominio::IGerenciadorChaves {
public:
    bool    salvarChave(const QString&, const QString&) override { return true; }
    QString recuperarChave(const QString&) const override { return {}; }
    bool    removerChave(const QString&) override { return true; }
    bool    inicializar() override { return true; }
};
} // anon

class TestDialogoConfiguracoesAparencia : public QObject {
    Q_OBJECT
private slots:
    void aberturaModoEscuro_radioEscuroChecked();
    void clickRadioClaro_aplicaTemaImediatamente();
};

void TestDialogoConfiguracoesAparencia::aberturaModoEscuro_radioEscuroChecked() {
    tema::definirModo(tema::ModoTema::Escuro);
    ChavesFake chaves;
    apresentacao::DialogoConfiguracoes dlg(chaves);
    auto* radio = dlg.findChild<QRadioButton*>("aparenciaRadioEscuro");
    QVERIFY2(radio, "QRadioButton aparenciaRadioEscuro não encontrado");
    QVERIFY(radio->isChecked());
}

void TestDialogoConfiguracoesAparencia::clickRadioClaro_aplicaTemaImediatamente() {
    tema::definirModo(tema::ModoTema::Escuro);
    ChavesFake chaves;
    apresentacao::DialogoConfiguracoes dlg(chaves);

    QSignalSpy spy(&tema::notificador(), &tema::Notificador::modoMudou);
    auto* radio = dlg.findChild<QRadioButton*>("aparenciaRadioClaro");
    QVERIFY(radio);
    radio->setChecked(true);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).value<tema::ModoTema>(), tema::ModoTema::Claro);
    QCOMPARE(tema::modoAtual(), tema::ModoTema::Claro);
}

QTEST_MAIN(TestDialogoConfiguracoesAparencia)
#include "test_dialogo_configuracoes_aparencia.moc"
