#include "apresentacao/widgets/aba_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QTest>
#include <QObject>

namespace {

class RepositorioDecksFake : public dominio::IRepositorioDecks {
public:
    int qtdAtualizar = 0;
    void migrar() override {}
    void criar(const dominio::Deck&) override {}
    void atualizar(const dominio::Deck&) override { ++qtdAtualizar; }
    void deletar(const QString&) override {}
    std::optional<dominio::Deck> buscar(const QString& id) const override {
        if (id == "d1") {
            dominio::Deck d; d.id = "d1"; d.nome = "Teste"; return d;
        }
        return std::nullopt;
    }
    QVector<dominio::Deck> listar() const override { return {}; }
};

class ServicoFake : public dominio::IServicoDeckbuilder {
public:
    int qtdTentarAdicionar = 0;
    QString ultimaCartaAdicionada;
    dominio::ResultadoAdicao tentarAdicionar(dominio::Deck& d, const dominio::CartaPokemon& c) override {
        ++qtdTentarAdicionar;
        ultimaCartaAdicionada = c.id;
        dominio::DeckItem it;
        it.carta_id_api = c.id; it.nome = c.nome; it.quantidade = 1;
        it.supertipo = c.supertipo;
        d.itens.append(it);
        return dominio::ResultadoAdicao::Ok;
    }
    void remover(dominio::Deck&, const QString&) override {}
    dominio::EstadoValidacao validar(const dominio::Deck& d) const override {
        dominio::EstadoValidacao e;
        for (const auto& it : d.itens) e.total += it.quantidade;
        e.completo = e.total == 60; e.valido = e.completo;
        return e;
    }
};

class CacheFake : public dominio::IGerenciadorCache {
public:
    bool salvarCarta(const dominio::CartaPokemon&) override { return true; }
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString&) const override { return std::nullopt; }
    bool salvarImagem(const QString&, const QByteArray&) override { return true; }
    std::optional<QByteArray> recuperarImagem(const QString&) const override { return std::nullopt; }
};

class ClienteFake : public dominio::IClienteHttp {
public:
    void get(const QString&, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)>) override {}
    void cancelarPendentes() override {}
};

class RepositorioCartasFake : public dominio::IRepositorioCartas {
public:
    void buscarCartas(const QString&, int, int,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void buscarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}
    bool disponivel() const override { return true; }
};

class SerializadorFake : public dominio::ISerializadorPtcgl {
public:
    QString emitir(const dominio::Deck&) const override { return QStringLiteral("fake"); }
    dominio::ResultadoParsePtcgl parsear(const QString&) const override {
        return dominio::Deck{};
    }
};

} // anon

class TestAbaDeckbuilder : public QObject {
    Q_OBJECT
private slots:
    void carregaDeckPorId();
    void cliqueAdicionarChamaServico();
    void editarNomeDisparaAutoSaveDebounce500ms();
};

void TestAbaDeckbuilder::carregaDeckPorId() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, cli, cache);
    QCOMPARE(aba.nomeDeck(), QStringLiteral("Teste"));
}

void TestAbaDeckbuilder::cliqueAdicionarChamaServico() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, cli, cache);

    dominio::CartaPokemon c; c.id = "pal-191"; c.nome = "Pikachu ex"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(c);

    QCOMPARE(serv->qtdTentarAdicionar, 1);
    QCOMPARE(serv->ultimaCartaAdicionada, QStringLiteral("pal-191"));
}

void TestAbaDeckbuilder::editarNomeDisparaAutoSaveDebounce500ms() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, cli, cache);

    aba.simularEditarNome("Pikachu Box A");
    aba.simularEditarNome("Pikachu Box AB");
    aba.simularEditarNome("Pikachu Box ABC");
    QCOMPARE(repo->qtdAtualizar, 0);

    QTest::qWait(700);
    QCOMPARE(repo->qtdAtualizar, 1);
}

QTEST_MAIN(TestAbaDeckbuilder)
#include "test_aba_deckbuilder.moc"
