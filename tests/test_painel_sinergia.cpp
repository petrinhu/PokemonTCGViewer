#include "apresentacao/widgets/painel_sinergia.h"
#include "dominio/interfaces/i_servico_sinergia.h"

#include <QTest>
#include <QObject>
#include <QSignalSpy>
#include <QListWidget>
#include <QPushButton>

namespace {

class ServicoSinergiaFake : public dominio::IServicoSinergia {
public:
    QVector<dominio::SugestaoSinergia> resposta;
    QString                             erro;
    dominio::ParametrosSinergia         capturado;
    int                                 chamadas = 0;

    void sugerir(const dominio::ParametrosSinergia& p,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> cb) override
    {
        ++chamadas;
        capturado = p;
        cb(resposta, erro);
    }
};

dominio::SugestaoSinergia mkSug(const QString& nome, double freq, double cop) {
    dominio::SugestaoSinergia s;
    s.carta.nome = nome;
    s.freq_decks = freq;
    s.copias_medio = cop;
    return s;
}

} // anon

class TestPainelSinergia : public QObject {
    Q_OBJECT
private slots:
    void estadoVazioSemPivots();
    void botaoSugerirDesabilitadoSemPivots();
    void botaoSugerirHabilitadoCom1Pivot();
    void comboboxFormatoTrocaParametroPassadoAoServico();
    void listaSugestoesRenderizadasComFreqEcopias();
    void cliqueSugestaoEmiteSinal();
    void erroDoServicoExibeMensagem();
};

void TestPainelSinergia::estadoVazioSemPivots() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    apresentacao::PainelSinergia p(svc);
    QCOMPARE(p.estado(), apresentacao::PainelSinergia::Estado::Vazio);
}

void TestPainelSinergia::botaoSugerirDesabilitadoSemPivots() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    apresentacao::PainelSinergia p(svc);
    auto* btn = p.findChild<QPushButton*>("primary");
    QVERIFY(btn);
    QVERIFY(!btn->isEnabled());
}

void TestPainelSinergia::botaoSugerirHabilitadoCom1Pivot() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    apresentacao::PainelSinergia p(svc);
    p.setPivots({ "pal-191" });
    auto* btn = p.findChild<QPushButton*>("primary");
    QVERIFY(btn->isEnabled());
}

void TestPainelSinergia::comboboxFormatoTrocaParametroPassadoAoServico() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    apresentacao::PainelSinergia p(svc);
    p.setPivots({ "x" });
    p.simularSelecionarFormato(dominio::FormatoLegal::Expanded);
    p.simularClicarSugerir();
    QCOMPARE(svc->capturado.formato, dominio::FormatoLegal::Expanded);
}

void TestPainelSinergia::listaSugestoesRenderizadasComFreqEcopias() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    svc->resposta = { mkSug("Iono", 0.87, 4.0), mkSug("Boss", 0.50, 2.0) };

    apresentacao::PainelSinergia p(svc);
    p.setPivots({ "x" });
    p.simularClicarSugerir();

    QCOMPARE(p.estado(), apresentacao::PainelSinergia::Estado::Resultados);
    auto* lista = p.findChild<QListWidget*>();
    QVERIFY(lista);
    QCOMPARE(lista->count(), 2);
    QVERIFY(lista->item(0)->text().contains("Iono"));
    QVERIFY(lista->item(0)->text().contains("87%"));
    QVERIFY(lista->item(0)->text().contains("4.0"));
}

void TestPainelSinergia::cliqueSugestaoEmiteSinal() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    svc->resposta = { mkSug("Iono", 0.87, 4.0) };

    apresentacao::PainelSinergia p(svc);
    QSignalSpy spy(&p, &apresentacao::PainelSinergia::cartaSelecionadaParaPopover);

    p.setPivots({ "x" });
    p.simularClicarSugerir();

    auto* lista = p.findChild<QListWidget*>();
    QVERIFY(lista);
    QVERIFY(lista->count() > 0);
    emit lista->itemClicked(lista->item(0));

    QCOMPARE(spy.count(), 1);
}

void TestPainelSinergia::erroDoServicoExibeMensagem() {
    auto svc = std::make_shared<ServicoSinergiaFake>();
    svc->erro = "Falha de teste";

    apresentacao::PainelSinergia p(svc);
    p.setPivots({ "x" });
    p.simularClicarSugerir();

    QCOMPARE(p.estado(), apresentacao::PainelSinergia::Estado::Erro);
}

QTEST_MAIN(TestPainelSinergia)
#include "test_painel_sinergia.moc"
