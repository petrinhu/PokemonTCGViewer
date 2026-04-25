#include "servico/servico_sinergia.h"
#include "dominio/entidades/regulamentos.h"

#include <QTest>
#include <QObject>

namespace {

dominio::CartaPokemon mkCarta(const QString& id, const QString& nome,
                              const QString& set_p, const QString& numero,
                              const QString& reg_mark = "H",
                              const QString& supertipo = "Trainer",
                              const QStringList& subtipos = {})
{
    dominio::CartaPokemon c;
    c.id              = id;
    c.nome            = nome;
    c.colecao_ptcgo   = set_p;
    c.numero          = numero;
    c.regulation_mark = reg_mark;
    c.supertipo       = supertipo;
    c.subtipos        = subtipos;
    return c;
}

dominio::Deck mkDeck(int /*pos*/, std::initializer_list<std::tuple<QString,QString,int>> itens) {
    dominio::Deck d;
    for (const auto& [set, num, qtd] : itens) {
        dominio::DeckItem it;
        it.set_ptcgo  = set;
        it.numero     = num;
        it.quantidade = qtd;
        it.nome       = set + "/" + num;
        d.itens.append(it);
    }
    return d;
}

} // anon

class TestServicoSinergia : public QObject {
    Q_OBJECT
private slots:
    void pesoColocacao_perfilLogaritmico();
    void rankingPorScorePonderadoColocacao();
    void thresholdDescartaBaixaFrequencia();
    void cartasPivotSaoExcluidas();
    void energiasBasicasSaoExcluidas();
    void filtroStandardOcultaMarkAntigo();
    void filtroExpandedAceitaMarksDeBaC();
    void filtroSemFiltroAceitaTudo();
    void copiasMedioCalculadoSomenteEntreDecksComACarta();
};

void TestServicoSinergia::pesoColocacao_perfilLogaritmico() {
    QVERIFY(qFuzzyCompare(servico::ServicoSinergia::pesoColocacao(1), 1.0));
    QVERIFY(qAbs(servico::ServicoSinergia::pesoColocacao(8) - 0.5) < 0.01);
    QVERIFY(qAbs(servico::ServicoSinergia::pesoColocacao(64) - 0.0) < 0.01);
}

void TestServicoSinergia::rankingPorScorePonderadoColocacao() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"PAF","091",4}}) },
        { 8, mkDeck(8, {{"PAL","172",2}}) },
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["PAF/091"] = mkCarta("paf-091", "Iono",  "PAF", "091");
    meta["PAL/172"] = mkCarta("pal-172", "Boss",  "PAL", "172");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 2);
    QCOMPARE(r[0].carta.nome, QStringLiteral("Iono"));
    QCOMPARE(r[1].carta.nome, QStringLiteral("Boss"));
    QVERIFY(r[0].score > r[1].score);
}

void TestServicoSinergia::thresholdDescartaBaixaFrequencia() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"PAF","091",4},{"PAL","172",2}}) },
        { 2, mkDeck(2, {{"PAL","172",2}}) },
        { 3, mkDeck(3, {{"PAL","172",2}}) },
        { 4, mkDeck(4, {{"PAL","172",2}}) },
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["PAF/091"] = mkCarta("paf-091","Iono","PAF","091");
    meta["PAL/172"] = mkCarta("pal-172","Boss","PAL","172");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.5;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 1);
    QCOMPARE(r.first().carta.nome, QStringLiteral("Boss"));
}

void TestServicoSinergia::cartasPivotSaoExcluidas() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"PAL","191",3},{"PAF","091",4}}) }
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["PAL/191"] = mkCarta("pal-191","Dragapult ex","PAL","191");
    meta["PAF/091"] = mkCarta("paf-091","Iono","PAF","091");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {"pal-191"}, p, meta);

    QCOMPARE(r.size(), 1);
    QCOMPARE(r.first().carta.id, QStringLiteral("paf-091"));
}

void TestServicoSinergia::energiasBasicasSaoExcluidas() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"SVE","001",10},{"PAF","091",4}}) }
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["SVE/001"] = mkCarta("sve-001","Basic Fire Energy","SVE","001","H","Energy",{"Basic"});
    meta["PAF/091"] = mkCarta("paf-091","Iono","PAF","091");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 1);
    QCOMPARE(r.first().carta.id, QStringLiteral("paf-091"));
}

void TestServicoSinergia::filtroStandardOcultaMarkAntigo() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"OLD","001",4}}) }
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["OLD/001"] = mkCarta("old-001","Antiga","OLD","001","E");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::Standard;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 0);
}

void TestServicoSinergia::filtroExpandedAceitaMarksDeBaC() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"OLD","001",4}}) }
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["OLD/001"] = mkCarta("old-001","Antiga","OLD","001","C");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::Expanded;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 1);
}

void TestServicoSinergia::filtroSemFiltroAceitaTudo() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"OLD","001",4}}) }
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["OLD/001"] = mkCarta("old-001","Antiga","OLD","001","");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    QCOMPARE(r.size(), 1);
}

void TestServicoSinergia::copiasMedioCalculadoSomenteEntreDecksComACarta() {
    QVector<QPair<int, dominio::Deck>> amostra = {
        { 1, mkDeck(1, {{"PAF","091",4}}) },
        { 2, mkDeck(2, {{"PAF","091",2}}) },
        { 3, mkDeck(3, {{"PAL","172",1}}) },
    };
    QHash<QString, dominio::CartaPokemon> meta;
    meta["PAF/091"] = mkCarta("paf-091","Iono","PAF","091");
    meta["PAL/172"] = mkCarta("pal-172","Boss","PAL","172");

    dominio::ParametrosSinergia p;
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::SemFiltro;
    auto r = servico::ServicoSinergia::rankear(amostra, {}, p, meta);

    auto iono = std::find_if(r.begin(), r.end(),
        [](const auto& s){ return s.carta.id == "paf-091"; });
    QVERIFY(iono != r.end());
    QCOMPARE(iono->copias_medio, 3.0);
    QVERIFY(qAbs(iono->freq_decks - (2.0/3.0)) < 0.001);
}

QTEST_APPLESS_MAIN(TestServicoSinergia)
#include "test_servico_sinergia.moc"
