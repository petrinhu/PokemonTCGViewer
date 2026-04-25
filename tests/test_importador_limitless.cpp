// F25.2 — testes do ImportadorLimitlessHttp
#include "infraestrutura/repositorios/importador_limitless_http.h"
#include "infraestrutura/repositorios/repositorio_decklists_limitless.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/entidades/deck.h"

#include <QTest>
#include <QObject>

namespace {

class ClienteFake : public dominio::IClienteHttp {
public:
    QMap<QString, QByteArray> respostas; // url -> resposta
    QStringList urls_chamadas;
    void get(const QString& url, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)> cb) override {
        urls_chamadas << url;
        if (auto it = respostas.find(url); it != respostas.end()) cb(*it, {});
        else cb({}, QStringLiteral("404"));
    }
    void cancelarPendentes() override {}
};

class RepoCartasFake : public dominio::IRepositorioCartas {
public:
    QMap<QString, dominio::CartaPokemon> cartas; // id -> carta
    void buscarCartas(const QString&, int, int,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void buscarCartaPorId(const QString& id,
        std::function<void(dominio::CartaPokemon, QString)> cb) override {
        if (auto it = cartas.find(id); it != cartas.end()) cb(*it, {});
        else cb({}, QStringLiteral("nao encontrada"));
    }
    bool disponivel() const override { return true; }
};

const QByteArray HTML_DECK_PEQUENO = R"(
<html><head><title>Pikachu Box by Tester – Limitless</title></head><body>
<h2>Pokémon (8)</h2>
<div class="decklist-card" data-set="PAL" data-number="191">
  <a class="card-link"><span class="card-count">4</span><span class="card-name">Pikachu ex</span></a>
</div>
<div class="decklist-card" data-set="MEW" data-number="161">
  <a class="card-link"><span class="card-count">4</span><span class="card-name">Mew ex</span></a>
</div>
<h2>Trainer (52)</h2>
<div class="decklist-card" data-set="PAL" data-number="91">
  <a class="card-link"><span class="card-count">4</span><span class="card-name">Iono</span></a>
</div>
<div class="decklist-card" data-set="PAL" data-number="123">
  <a class="card-link"><span class="card-count">1</span><span class="card-name">Rescue Board</span></a>
</div>
<h2>Energy (4)</h2>
<div class="decklist-card" data-set="SVE" data-number="8">
  <a class="card-link"><span class="card-count">4</span><span class="card-name">Lightning Energy</span></a>
</div>
</body></html>
)";

class CacheVazia : public dominio::IGerenciadorCache {
public:
    bool salvarCarta(const dominio::CartaPokemon&) override { return true; }
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString&) const override { return std::nullopt; }
    bool salvarImagem(const QString&, const QByteArray&) override { return true; }
    std::optional<QByteArray> recuperarImagem(const QString&) const override { return std::nullopt; }
};

} // anon

class TestImportadorLimitless : public QObject {
    Q_OBJECT
private slots:
    void importar_idValido_retornaDeckComItens();
    void importar_urlCompleta_extraiId();
    void importar_idInvalido_retornaErro();
    void importar_404deveRetornarErro();
    void baixarDeck_retornaItensComSetENumero();
    void importar_ResolveSujetypeTrainerERegulationMark();
};

void TestImportadorLimitless::importar_idValido_retornaDeckComItens() {
    ClienteFake cliente;
    RepoCartasFake repo;
    cliente.respostas["https://limitlesstcg.com/decks/list/123"] = HTML_DECK_PEQUENO;

    // pre-popular cache da API: a Energy section vai disparar GET pra detectar subtype Basic
    dominio::CartaPokemon en;
    en.id = "sve-8"; en.supertipo = "Energy"; en.subtipos = {"Basic"};
    repo.cartas["sve-8"] = en;

    infraestrutura::ImportadorLimitlessHttp imp(cliente, repo);
    dominio::ResultadoParsePtcgl resultado;
    bool chamado = false;
    imp.importar("123", [&](dominio::ResultadoParsePtcgl r) {
        resultado = std::move(r); chamado = true;
    });

    // Aguardar callbacks (pode ter fetch async). Em teste com ClienteFake sync, é imediato.
    QTRY_VERIFY_WITH_TIMEOUT(chamado, 2000);

    auto* deck = std::get_if<dominio::Deck>(&resultado);
    QVERIFY2(deck, "esperava Deck, recebeu erro");
    QCOMPARE(deck->itens.size(), 5);
    QCOMPARE(deck->nome, QStringLiteral("Pikachu Box by Tester"));
    QCOMPARE(deck->itens[0].nome, QStringLiteral("Pikachu ex"));
    QCOMPARE(deck->itens[0].set_ptcgo, QStringLiteral("PAL"));
    QCOMPARE(deck->itens[0].numero, QStringLiteral("191"));
    QCOMPARE(deck->itens[0].quantidade, 4);
    QCOMPARE(deck->itens[0].supertipo, QStringLiteral("Pokémon"));
    QVERIFY(!deck->itens[0].subtipo_basic);

    QCOMPARE(deck->itens[4].supertipo, QStringLiteral("Energy"));
    QVERIFY(deck->itens[4].subtipo_basic); // Lightning Energy SVE-8 marcada como básica
}

void TestImportadorLimitless::importar_urlCompleta_extraiId() {
    ClienteFake cliente;
    RepoCartasFake repo;
    cliente.respostas["https://limitlesstcg.com/decks/list/456"] = HTML_DECK_PEQUENO;
    dominio::CartaPokemon en; en.id = "sve-8"; en.supertipo = "Energy"; en.subtipos = {"Basic"};
    repo.cartas["sve-8"] = en;

    infraestrutura::ImportadorLimitlessHttp imp(cliente, repo);
    bool chamado = false;
    imp.importar("https://limitlesstcg.com/decks/list/456", [&](auto) { chamado = true; });
    QTRY_VERIFY_WITH_TIMEOUT(chamado, 2000);
    QVERIFY(cliente.urls_chamadas.contains("https://limitlesstcg.com/decks/list/456"));
}

void TestImportadorLimitless::importar_idInvalido_retornaErro() {
    ClienteFake cliente; RepoCartasFake repo;
    infraestrutura::ImportadorLimitlessHttp imp(cliente, repo);
    bool chamado = false;
    dominio::ResultadoParsePtcgl r;
    imp.importar("texto-invalido-sem-numero", [&](auto x) { r = x; chamado = true; });
    QTRY_VERIFY_WITH_TIMEOUT(chamado, 2000);
    QVERIFY(std::holds_alternative<dominio::ErroParsePtcgl>(r));
}

void TestImportadorLimitless::importar_404deveRetornarErro() {
    ClienteFake cliente; RepoCartasFake repo;
    // sem resposta cadastrada -> ClienteFake retorna erro
    infraestrutura::ImportadorLimitlessHttp imp(cliente, repo);
    bool chamado = false;
    dominio::ResultadoParsePtcgl r;
    imp.importar("999", [&](auto x) { r = x; chamado = true; });
    QTRY_VERIFY_WITH_TIMEOUT(chamado, 2000);
    QVERIFY(std::holds_alternative<dominio::ErroParsePtcgl>(r));
}

void TestImportadorLimitless::baixarDeck_retornaItensComSetENumero() {
    ClienteFake cli;
    CacheVazia cache;

    cli.respostas["https://limitlesstcg.com/decks/list/12345"] = QByteArray(R"(
<html><head><title>Test Deck – Limitless</title></head><body>
<h2>Pokémon (8)</h2>
<div class="decklist-card" data-set="PAL" data-number="191"><a><span class="card-count">3</span><span class="card-name">Dragapult ex</span></a></div>
<div class="decklist-card" data-set="OBF" data-number="123"><a><span class="card-count">2</span><span class="card-name">Pikachu</span></a></div>
<h2>Trainer (4)</h2>
<div class="decklist-card" data-set="PAF" data-number="091"><a><span class="card-count">4</span><span class="card-name">Iono</span></a></div>
</body></html>)");

    infraestrutura::RepositorioDecklistsLimitless repo(cli, cache);

    bool chamou = false;
    repo.baixarDeck("12345", [&](dominio::Deck d, QString err) {
        chamou = true;
        QVERIFY(err.isEmpty());
        QCOMPARE(d.nome, QStringLiteral("Test Deck"));
        QCOMPARE(d.itens.size(), 3);
        QCOMPARE(d.itens[0].set_ptcgo, QStringLiteral("PAL"));
        QCOMPARE(d.itens[0].numero,    QStringLiteral("191"));
        QCOMPARE(d.itens[0].quantidade, 3);
    });
    QVERIFY(chamou);
}

void TestImportadorLimitless::importar_ResolveSujetypeTrainerERegulationMark() {
    ClienteFake cliente;
    RepoCartasFake repo;
    cliente.respostas["https://limitlesstcg.com/decks/list/789"] = HTML_DECK_PEQUENO;

    // Resolver cartas: Energy básica, Trainer Supporter, Pokémon
    dominio::CartaPokemon en;
    en.id = "sve-8";
    en.supertipo = "Energy";
    en.subtipos = { "Basic" };
    en.regulation_mark = "G";
    repo.cartas["sve-8"] = en;

    dominio::CartaPokemon trainerSupporter;
    trainerSupporter.id = "pal-91";
    trainerSupporter.supertipo = "Trainer";
    trainerSupporter.subtipos = { "Supporter" };
    trainerSupporter.regulation_mark = "G";
    repo.cartas["pal-91"] = trainerSupporter;

    dominio::CartaPokemon trainerTool;
    trainerTool.id = "pal-123";
    trainerTool.supertipo = "Trainer";
    trainerTool.subtipos = { "Pokémon Tool" };
    trainerTool.regulation_mark = "F";
    repo.cartas["pal-123"] = trainerTool;

    infraestrutura::ImportadorLimitlessHttp imp(cliente, repo);
    dominio::ResultadoParsePtcgl resultado;
    bool chamado = false;
    imp.importar("789", [&](dominio::ResultadoParsePtcgl r) {
        resultado = std::move(r);
        chamado = true;
    });

    QTRY_VERIFY_WITH_TIMEOUT(chamado, 2000);

    auto* deck = std::get_if<dominio::Deck>(&resultado);
    QVERIFY2(deck, "esperava Deck, recebeu erro");
    QCOMPARE(deck->itens.size(), 5);

    // Energy (índice 4): deve ter regulation_mark "G"
    const auto& itemEnergy = deck->itens[4];
    QCOMPARE(itemEnergy.supertipo, QStringLiteral("Energy"));
    QCOMPARE(itemEnergy.regulation_mark, QStringLiteral("G"));
    QVERIFY(itemEnergy.subtipo_basic);

    // Trainer Supporter (índice 2): deve ter subtipo_trainer "Supporter" e regulation_mark "G"
    const auto& itemSupporter = deck->itens[2];
    QCOMPARE(itemSupporter.supertipo, QStringLiteral("Trainer"));
    QCOMPARE(itemSupporter.subtipo_trainer, QStringLiteral("Supporter"));
    QCOMPARE(itemSupporter.regulation_mark, QStringLiteral("G"));

    // Trainer Tool (índice 3): deve ter subtipo_trainer "Tool" (normalizado de "Pokémon Tool") e regulation_mark "F"
    const auto& itemTool = deck->itens[3];
    QCOMPARE(itemTool.supertipo, QStringLiteral("Trainer"));
    QCOMPARE(itemTool.subtipo_trainer, QStringLiteral("Tool"));
    QCOMPARE(itemTool.regulation_mark, QStringLiteral("F"));
}

QTEST_MAIN(TestImportadorLimitless)
#include "test_importador_limitless.moc"
