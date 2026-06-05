#include "apresentacao/widgets/aba_deckbuilder.h"
#include "apresentacao/widgets/painel_lista_deck.h"
#include "apresentacao/widgets/popover_carta.h"
#include "apresentacao/tema/tema.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_servico_sinergia.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QTest>
#include <QSignalSpy>
#include <QObject>
#include <QPushButton>

namespace {

class RepositorioDecksFake : public dominio::IRepositorioDecks {
public:
    int qtdAtualizar = 0;
    int qtdDeletar = 0;
    QString ultimoDeletado;
    dominio::Deck ultimoDeckAtualizado;
    void criar(const dominio::Deck&) override {}
    void atualizar(const dominio::Deck& d) override { ++qtdAtualizar; ultimoDeckAtualizado = d; }
    void deletar(const QString& id) override { ++qtdDeletar; ultimoDeletado = id; }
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
    int qtdRemoverEmLote = 0;
    QStringList ultimosIdsRemovidos;
    QString ultimaCartaAdicionada;
    bool forcarItemAcimaLimite = false; // força items_acima_limite preenchido em validar()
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
    void removerEmLote(dominio::Deck& d, const QStringList& ids) override {
        ++qtdRemoverEmLote;
        ultimosIdsRemovidos = ids;
        d.itens.erase(
            std::remove_if(d.itens.begin(), d.itens.end(),
                [&ids](const dominio::DeckItem& it) {
                    return ids.contains(it.carta_id_api);
                }),
            d.itens.end());
    }
    dominio::EstadoValidacao validar(const dominio::Deck& d) const override {
        dominio::EstadoValidacao e;
        for (const auto& it : d.itens) e.total += it.quantidade;
        e.completo = e.total == 60;
        if (forcarItemAcimaLimite) {
            e.items_acima_limite.append("carta-violadora");
            e.nomes_acima_limite.append("Pokemon-X");
            e.valido = false;
        } else {
            e.valido = e.completo;
        }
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

class ServicoConsultaFake : public dominio::IServicoConsultaCartas {
public:
    void consultarCartas(const QString&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
    void consultarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}
    void consultarCartasComCriterios(const dominio::CriteriosBusca&,
        std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
};

class SerializadorFake : public dominio::ISerializadorPtcgl {
public:
    QString emitir(const dominio::Deck&) const override { return QStringLiteral("fake"); }
    dominio::ResultadoParsePtcgl parsear(const QString&) const override {
        return dominio::Deck{};
    }
};

class ServicoSinergiaFake : public dominio::IServicoSinergia {
public:
    int chamadas = 0;
    dominio::ParametrosSinergia capturado;
    void sugerir(const dominio::ParametrosSinergia& p,
        std::function<void(QVector<dominio::SugestaoSinergia>, QString)> cb) override
    {
        ++chamadas;
        capturado = p;
        cb({}, {});
    }
};

} // anon

class TestAbaDeckbuilder : public QObject {
    Q_OBJECT
private slots:
    void carregaDeckPorId();
    void cliqueAdicionarChamaServico();
    void editarNomeDisparaAutoSaveDebounce500ms();
    void popover_quantidadeIgualA4_botaoAdicionarFicaDisabled();
    void headerValidade_renderizaCorPorEstado();
    void simularDeletarDeck_deletaERemoveAba();
    void energiaBasicaNaoTemCheckbox();
    void marcarPivotEmiteSinal();
    void marcar4oPivotDesabilitaOutrosNaoMarcados();
    void checkboxPivotPersisteNoDeck();
    void botaoSugerirChamaServicoComPivotsCorretos();

    // F38 — deletar selecionadas (UI)
    void deletarSelecionadas_botaoExisteEDisabledQuandoVazio();
    void deletarSelecionadas_marcarSelecaoHabilitaBotao();
    void deletarSelecionadas_confirmarRemoveDoServicoEReRenderiza();
    void deletarSelecionadas_cancelarNaoRemove();
    void deletarSelecionadas_selecaoIndependenteDePivots();
};

void TestAbaDeckbuilder::carregaDeckPorId() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);
    QCOMPARE(aba.nomeDeck(), QStringLiteral("Teste"));
}

void TestAbaDeckbuilder::cliqueAdicionarChamaServico() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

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
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    aba.simularEditarNome("Pikachu Box A");
    aba.simularEditarNome("Pikachu Box AB");
    aba.simularEditarNome("Pikachu Box ABC");
    QCOMPARE(repo->qtdAtualizar, 0);

    QTest::qWait(700);
    QCOMPARE(repo->qtdAtualizar, 1);
}

void TestAbaDeckbuilder::popover_quantidadeIgualA4_botaoAdicionarFicaDisabled() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    auto* popover = aba.findChild<apresentacao::PopoverCarta*>();
    QVERIFY2(popover, "AbaDeckbuilder deve ter um PopoverCarta filho");

    dominio::CartaPokemon c;
    c.id = "pika-001"; c.nome = "Pikachu ex"; c.supertipo = "Pokémon";
    // Quantidade = 4, não é energia básica → botão deve ficar desabilitado.
    popover->definirCarta(c, /*quantidade_no_deck=*/4, /*eh_basica=*/false);

    auto* btnAdd = popover->findChild<QPushButton*>("primary");
    QVERIFY2(btnAdd, "botão adicionar (objectName='primary') não encontrado no popover");
    QVERIFY2(!btnAdd->isEnabled(),
             "btn Adicionar deve ficar disabled quando quantidade >= 4 e não é energia básica");
}

void TestAbaDeckbuilder::headerValidade_renderizaCorPorEstado() {
    // --- Estado 1: deck incompleto (< 60 cartas) → cor de aviso (amarelo), símbolo ⚠ ---
    {
        auto repo  = std::make_shared<RepositorioDecksFake>();
        auto serv  = std::make_shared<ServicoFake>();
        auto repC  = std::make_shared<RepositorioCartasFake>();
        auto serial = std::make_shared<SerializadorFake>();
        auto servC = std::make_shared<ServicoConsultaFake>();
        auto sin   = std::make_shared<ServicoSinergiaFake>();
        ClienteFake cli; CacheFake cache;
        apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

        auto* lbl = aba.findChild<QLabel*>("labelValidade");
        QVERIFY2(lbl, "labelValidade não encontrado (estado incompleto)");
        QVERIFY2(lbl->text().contains("0/60"),
                 qPrintable("esperado '0/60' no label, obtido: " + lbl->text()));
        QVERIFY2(lbl->text().contains(QStringLiteral("⚠")),
                 qPrintable("esperado '⚠' no label incompleto, obtido: " + lbl->text()));
        // Cor de aviso (variante de TEXTO, AA — AUD-A11Y-3) deve aparecer no HTML do label.
        QVERIFY2(lbl->text().contains(tema::avisoTexto()),
                 qPrintable("esperado cor avisoTexto '" + tema::avisoTexto() + "', obtido: " + lbl->text()));
    }

    // --- Estado 2: deck completo e válido (60 cartas, sem violação) → positivo (verde), ✓ ---
    {
        auto repo  = std::make_shared<RepositorioDecksFake>();
        auto serv  = std::make_shared<ServicoFake>();
        auto repC  = std::make_shared<RepositorioCartasFake>();
        auto serial = std::make_shared<SerializadorFake>();
        auto servC = std::make_shared<ServicoConsultaFake>();
        auto sin   = std::make_shared<ServicoSinergiaFake>();
        ClienteFake cli; CacheFake cache;
        apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

        for (int i = 0; i < 60; ++i) {
            dominio::CartaPokemon c;
            c.id = QString("c%1").arg(i); c.nome = "Carta"; c.supertipo = "Pokémon";
            aba.simularAdicionarCarta(c);
        }

        auto* lbl = aba.findChild<QLabel*>("labelValidade");
        QVERIFY2(lbl, "labelValidade não encontrado (estado completo)");
        QVERIFY2(lbl->text().contains("60/60"),
                 qPrintable("esperado '60/60' no label, obtido: " + lbl->text()));
        QVERIFY2(lbl->text().contains(QStringLiteral("✓")),
                 qPrintable("esperado '✓' no label válido, obtido: " + lbl->text()));
        QVERIFY2(lbl->text().contains(tema::positivo()),
                 qPrintable("esperado cor positivo '" + tema::positivo() + "', obtido: " + lbl->text()));
    }

    // --- Estado 3: violação de limite (items_acima_limite não vazio) → negativo (vermelho), ⚠ ---
    {
        auto repo  = std::make_shared<RepositorioDecksFake>();
        auto serv  = std::make_shared<ServicoFake>();
        serv->forcarItemAcimaLimite = true;
        auto repC  = std::make_shared<RepositorioCartasFake>();
        auto serial = std::make_shared<SerializadorFake>();
        auto servC = std::make_shared<ServicoConsultaFake>();
        auto sin   = std::make_shared<ServicoSinergiaFake>();
        ClienteFake cli; CacheFake cache;
        apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

        // Adicionar ao menos 1 carta para que rerenderizar() seja chamado após a construção.
        dominio::CartaPokemon c;
        c.id = "violadora"; c.nome = "Pokémon X"; c.supertipo = "Pokémon";
        aba.simularAdicionarCarta(c);

        auto* lbl = aba.findChild<QLabel*>("labelValidade");
        QVERIFY2(lbl, "labelValidade não encontrado (estado violação)");
        QVERIFY2(lbl->text().contains(QStringLiteral("⚠")),
                 qPrintable("esperado '⚠' no label com violação, obtido: " + lbl->text()));
        QVERIFY2(lbl->text().contains(tema::negativo()),
                 qPrintable("esperado cor negativo '" + tema::negativo() + "', obtido: " + lbl->text()));
    }
}

void TestAbaDeckbuilder::simularDeletarDeck_deletaERemoveAba() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    QSignalSpy spy(&aba, &apresentacao::AbaDeckbuilder::deckDeletado);
    aba.simularClicarBotaoDeletar();

    QCOMPARE(repo->qtdDeletar, 1);
    QCOMPARE(repo->ultimoDeletado, QStringLiteral("d1"));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("d1"));
}

void TestAbaDeckbuilder::energiaBasicaNaoTemCheckbox() {
    apresentacao::PainelListaDeck p;
    dominio::Deck d;
    dominio::DeckItem energia;
    energia.carta_id_api = "energy-1";
    energia.nome         = "Basic Fire Energy";
    energia.supertipo    = "Energy";
    energia.subtipo_basic = true;
    energia.quantidade   = 10;
    d.itens.append(energia);
    dominio::EstadoValidacao v;
    p.atualizar(d, v);

    QCOMPARE(p.contagemCheckboxesVisiveis(), 0);
}

void TestAbaDeckbuilder::marcarPivotEmiteSinal() {
    apresentacao::PainelListaDeck p;
    dominio::Deck d;
    dominio::DeckItem it;
    it.carta_id_api = "pal-191";
    it.nome         = "Dragapult ex";
    it.supertipo    = "Pokémon";
    it.subtipo_basic = false;
    it.quantidade   = 4;
    d.itens.append(it);
    dominio::EstadoValidacao v;
    p.atualizar(d, v);

    QSignalSpy spy(&p, &apresentacao::PainelListaDeck::pivotsAlterados);
    p.simularAlternarPivot("pal-191", true);

    QCOMPARE(spy.count(), 1);
    auto recebido = spy.takeFirst().at(0).toStringList();
    QCOMPARE(recebido, QStringList{ "pal-191" });
}

void TestAbaDeckbuilder::marcar4oPivotDesabilitaOutrosNaoMarcados() {
    apresentacao::PainelListaDeck p;
    dominio::Deck d;
    for (int i = 0; i < 5; ++i) {
        dominio::DeckItem it;
        it.carta_id_api = QString("p-%1").arg(i);
        it.nome         = QString("Pokemon %1").arg(i);
        it.supertipo    = "Pokémon";
        it.subtipo_basic = false;
        it.quantidade   = 1;
        d.itens.append(it);
    }
    dominio::EstadoValidacao v;
    p.atualizar(d, v);

    p.simularAlternarPivot("p-0", true);
    p.simularAlternarPivot("p-1", true);
    p.simularAlternarPivot("p-2", true);

    QVERIFY(!p.checkboxHabilitado("p-3"));
    QVERIFY(!p.checkboxHabilitado("p-4"));
    QVERIFY(p.checkboxHabilitado("p-0"));
}

void TestAbaDeckbuilder::checkboxPivotPersisteNoDeck() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;

    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC,
                                     sin, cli, cache);

    dominio::CartaPokemon c; c.id = "pal-191"; c.nome = "Dragapult ex"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(c);
    aba.simularAlternarPivot("pal-191", true);
    QTest::qWait(700);

    QVERIFY(repo->ultimoDeckAtualizado.pivots.contains("pal-191"));
}

void TestAbaDeckbuilder::botaoSugerirChamaServicoComPivotsCorretos() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;

    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC,
                                     sin, cli, cache);
    dominio::CartaPokemon c; c.id = "pal-191"; c.nome = "Dragapult ex"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(c);
    aba.simularAlternarPivot("pal-191", true);
    aba.simularClicarSugerir();

    QCOMPARE(sin->chamadas, 1);
    QCOMPARE(sin->capturado.carta_ids_pivots, QStringList{ "pal-191" });
}

// F38 — botão [Deletar selecionadas] presente no header e desabilitado quando
// nenhuma carta está marcada na coluna de seleção.
void TestAbaDeckbuilder::deletarSelecionadas_botaoExisteEDisabledQuandoVazio() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    auto* btn = aba.findChild<QPushButton*>("deletarSelecionadas");
    QVERIFY2(btn, "botão [Deletar selecionadas] (objectName='deletarSelecionadas') não encontrado");
    QVERIFY2(!btn->isEnabled(), "botão deve começar desabilitado quando nada está selecionado");
}

// F38 — marcar uma carta na coluna de seleção habilita o botão.
void TestAbaDeckbuilder::deletarSelecionadas_marcarSelecaoHabilitaBotao() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    dominio::CartaPokemon c; c.id = "pal-191"; c.nome = "Dragapult ex"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(c);

    aba.simularAlternarSelecao("pal-191", true);

    auto* btn = aba.findChild<QPushButton*>("deletarSelecionadas");
    QVERIFY(btn);
    QVERIFY2(btn->isEnabled(), "botão deve habilitar após marcar pelo menos 1 seleção");

    aba.simularAlternarSelecao("pal-191", false);
    QVERIFY2(!btn->isEnabled(), "botão deve voltar a desabilitado quando volta a 0 seleção");
}

// F38 — confirmar a deleção remove via servico->removerEmLote e re-renderiza.
void TestAbaDeckbuilder::deletarSelecionadas_confirmarRemoveDoServicoEReRenderiza() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    dominio::CartaPokemon a; a.id = "a"; a.nome = "Pikachu";   a.supertipo = "Pokémon";
    dominio::CartaPokemon b; b.id = "b"; b.nome = "Charizard"; b.supertipo = "Pokémon";
    dominio::CartaPokemon c; c.id = "c"; c.nome = "Bulbasaur"; c.supertipo = "Pokémon";
    aba.simularAdicionarCarta(a);
    aba.simularAdicionarCarta(b);
    aba.simularAdicionarCarta(c);

    aba.simularAlternarSelecao("a", true);
    aba.simularAlternarSelecao("c", true);

    aba.simularConfirmarDeletarSelecionadas(/*confirmar=*/true);

    QCOMPARE(serv->qtdRemoverEmLote, 1);
    // Os ids podem vir em qualquer ordem — comparar como conjunto.
    auto ids = serv->ultimosIdsRemovidos;
    ids.sort();
    QCOMPARE(ids, (QStringList{ "a", "c" }));

    // Após deletar, a seleção esvazia e o botão volta a desabilitado.
    auto* btn = aba.findChild<QPushButton*>("deletarSelecionadas");
    QVERIFY(btn);
    QVERIFY(!btn->isEnabled());
}

// F38 — cancelar não remove nada (servico não é chamado).
void TestAbaDeckbuilder::deletarSelecionadas_cancelarNaoRemove() {
    auto repo  = std::make_shared<RepositorioDecksFake>();
    auto serv  = std::make_shared<ServicoFake>();
    auto repC  = std::make_shared<RepositorioCartasFake>();
    auto serial = std::make_shared<SerializadorFake>();
    auto servC = std::make_shared<ServicoConsultaFake>();
    auto sin   = std::make_shared<ServicoSinergiaFake>();
    ClienteFake cli; CacheFake cache;
    apresentacao::AbaDeckbuilder aba("d1", repo, serv, repC, serial, servC, sin, cli, cache);

    dominio::CartaPokemon a; a.id = "a"; a.nome = "Pikachu"; a.supertipo = "Pokémon";
    aba.simularAdicionarCarta(a);
    aba.simularAlternarSelecao("a", true);

    aba.simularConfirmarDeletarSelecionadas(/*confirmar=*/false);

    QCOMPARE(serv->qtdRemoverEmLote, 0);
    auto* btn = aba.findChild<QPushButton*>("deletarSelecionadas");
    QVERIFY(btn);
    QVERIFY2(btn->isEnabled(),
             "ao cancelar, a seleção continua marcada e o botão segue habilitado");
}

// F38 — coluna de seleção é independente dos pivôs Sinergia: marcar/desmarcar
// uma não afeta a outra.
void TestAbaDeckbuilder::deletarSelecionadas_selecaoIndependenteDePivots() {
    apresentacao::PainelListaDeck p;
    dominio::Deck d;
    dominio::DeckItem it;
    it.carta_id_api  = "pal-191";
    it.nome          = "Dragapult ex";
    it.supertipo     = "Pokémon";
    it.subtipo_basic = false;
    it.quantidade    = 4;
    d.itens.append(it);
    dominio::EstadoValidacao v;
    p.atualizar(d, v);

    QSignalSpy spy_pivot(&p, &apresentacao::PainelListaDeck::pivotsAlterados);
    QSignalSpy spy_selec(&p, &apresentacao::PainelListaDeck::selecaoAlterada);

    p.simularAlternarSelecao("pal-191", true);

    QCOMPARE(spy_pivot.count(), 0);  // pivot intacto
    QCOMPARE(spy_selec.count(), 1);
    auto recebido = spy_selec.takeFirst().at(0).toStringList();
    QCOMPARE(recebido, QStringList{ "pal-191" });
    QVERIFY(p.pivots().isEmpty());
    QCOMPARE(p.selecao(), QStringList{ "pal-191" });
}

QTEST_MAIN(TestAbaDeckbuilder)
#include "test_aba_deckbuilder.moc"
