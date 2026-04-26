#include "servico/servico_sinergia.h"
#include "dominio/interfaces/i_repositorio_resultados.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/entidades/regulamentos.h"

#include <QTest>
#include <QObject>

namespace {

class RepoResultadosFake : public dominio::IRepositorioResultados {
public:
    QHash<QString, QVector<dominio::ResultadoCompetitivo>> respostas_busca;
    QHash<QString, dominio::Deck>                          respostas_deck;
    QString erro_busca;

    void buscarResultadosPorCarta(const QString& nome, int,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> cb) override
    {
        if (!erro_busca.isEmpty()) { cb({}, erro_busca); return; }
        cb(respostas_busca.value(nome), {});
    }

    void baixarDeck(const QString& id,
        std::function<void(dominio::Deck, QString)> cb) override
    {
        cb(respostas_deck.value(id), {});
    }
};

class ConsultaCartasFake : public dominio::IServicoConsultaCartas {
public:
    QHash<QString, dominio::CartaPokemon> por_id;
    QHash<QString, dominio::CartaPokemon> por_query;

    void consultarCartas(const QString& q,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> cb) override
    {
        if (por_query.contains(q)) cb({ por_query.value(q) }, {});
        else cb({}, {});
    }

    void consultarCartaPorId(const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> cb) override
    {
        if (por_id.contains(id)) cb(por_id.value(id), {});
        else cb({}, "nao encontrado");
    }

    void consultarCartasComCriterios(const dominio::CriteriosBusca&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
};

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

    // Task 8 — orquestração assíncrona
    void sugerir_intersecaoVaziaRetornaErro();
    void sugerir_pivotSemAparicoesRetornaErro();
    void sugerir_passaParametrosCorretosAoRanking();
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

void TestServicoSinergia::sugerir_intersecaoVaziaRetornaErro() {
    auto repo = std::make_shared<RepoResultadosFake>();
    auto cons = std::make_shared<ConsultaCartasFake>();
    cons->por_id["a"] = mkCarta("a","CartaA","SET","001");
    cons->por_id["b"] = mkCarta("b","CartaB","SET","002");

    dominio::ResultadoCompetitivo rc1; rc1.deck_id = "1"; rc1.colocacao = 1;
    dominio::ResultadoCompetitivo rc2; rc2.deck_id = "2"; rc2.colocacao = 1;
    repo->respostas_busca["SET/001"] = { rc1 };
    repo->respostas_busca["SET/002"] = { rc2 };

    auto svc = std::make_shared<servico::ServicoSinergia>(repo, cons);
    dominio::ParametrosSinergia p;
    p.carta_ids_pivots = { "a", "b" };

    QString erro_recebido;
    svc->sugerir(p, [&](auto, QString err) { erro_recebido = err; });
    QVERIFY(erro_recebido.contains("Nenhum deck"));
}

void TestServicoSinergia::sugerir_pivotSemAparicoesRetornaErro() {
    auto repo = std::make_shared<RepoResultadosFake>();
    auto cons = std::make_shared<ConsultaCartasFake>();
    cons->por_id["a"] = mkCarta("a","CartaA","SET","001");

    auto svc = std::make_shared<servico::ServicoSinergia>(repo, cons);
    dominio::ParametrosSinergia p;
    p.carta_ids_pivots = { "a" };

    QString erro_recebido;
    svc->sugerir(p, [&](auto, QString err) { erro_recebido = err; });
    QVERIFY(erro_recebido.contains("Nao encontrei"));
}

void TestServicoSinergia::sugerir_passaParametrosCorretosAoRanking() {
    auto repo = std::make_shared<RepoResultadosFake>();
    auto cons = std::make_shared<ConsultaCartasFake>();
    cons->por_id["a"] = mkCarta("a","CartaA","SET","001");
    cons->por_query["set.ptcgoCode:PAF number:091"] =
        mkCarta("paf-091","Iono","PAF","091","H");

    dominio::ResultadoCompetitivo r1; r1.deck_id = "d1"; r1.colocacao = 1;
    repo->respostas_busca["SET/001"] = { r1 };
    repo->respostas_deck["d1"] = mkDeck(1, {{"PAF","091",4}});

    auto svc = std::make_shared<servico::ServicoSinergia>(repo, cons);
    dominio::ParametrosSinergia p;
    p.carta_ids_pivots = { "a" };
    p.threshold_min = 0.0;
    p.formato = dominio::FormatoLegal::Standard;

    QVector<dominio::SugestaoSinergia> sugs;
    svc->sugerir(p, [&](auto s, QString) { sugs = s; });
    QCOMPARE(sugs.size(), 1);
    QCOMPARE(sugs.first().carta.id, QStringLiteral("paf-091"));
}

QTEST_APPLESS_MAIN(TestServicoSinergia)
#include "test_servico_sinergia.moc"
