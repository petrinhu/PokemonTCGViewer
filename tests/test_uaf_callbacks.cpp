// AUD-COD-1/2/3 (T4): regressão de use-after-free nos callbacks de rede.
// O F39 tornou abas/painéis páginas dinâmicas (deleteLater). Se um request
// está em vôo quando o widget é destruído, o callback NÃO pode tocar memória
// liberada — o fix captura `QPointer<Widget> self` e retorna cedo se `!self`.
//
// Este teste reproduz o cenário (callback capturado, widget destruído, callback
// disparado depois) para PainelBuscaCartas, que carrega o MESMO idioma usado em
// AbaCarta e StripCartasDeck. Sob ASan (build -DSANITIZE=ON) a remoção do guard
// causaria abort por heap-use-after-free; com o guard, o callback no-opa.

#include "apresentacao/widgets/painel_busca_cartas.h"

#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/entidades/carta_pokemon.h"

#include <QtTest>
#include <QLineEdit>
#include <QMap>
#include <functional>
#include <memory>

namespace {

struct CacheFake : dominio::IGerenciadorCache {
    bool salvarCarta(const dominio::CartaPokemon&) override { return true; }
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString&) const override { return std::nullopt; }
    bool salvarImagem(const QString&, const QByteArray&) override { return true; }
    std::optional<QByteArray> recuperarImagem(const QString&) const override { return std::nullopt; }
};

struct ClienteFake : dominio::IClienteHttp {
    void get(const QString&, const QMap<QString, QString>&,
             std::function<void(QByteArray, QString)>) override {}
    void cancelarPendentes() override {}
};

// Captura o callback de consultarCartas em vez de invocá-lo (simula request em vôo).
struct ServicoConsultaFake : dominio::IServicoConsultaCartas {
    std::function<void(QVector<dominio::CartaPokemon>, QString)> cb_cartas;
    void consultarCartas(const QString&,
            std::function<void(QVector<dominio::CartaPokemon>, QString)> cb) override {
        cb_cartas = std::move(cb);
    }
    void consultarCartaPorId(const QString&,
            std::function<void(dominio::CartaPokemon, QString)>) override {}
    void consultarCartasComCriterios(const dominio::CriteriosBusca&,
            std::function<void(QVector<dominio::CartaPokemon>, QString)>) override {}
};

} // anon

class TestUafCallbacks : public QObject {
    Q_OBJECT
private slots:
    void painelBuscaCartas_destruidoComCallbackEmVoo() {
        auto serv = std::make_shared<ServicoConsultaFake>();
        ClienteFake cli;
        CacheFake cache;

        auto* panel = new apresentacao::PainelBuscaCartas(serv, cli, cache);
        auto* campo = panel->findChild<QLineEdit*>();
        QVERIFY2(campo, "QLineEdit do painel de busca não encontrado");
        campo->setText(QStringLiteral("charizard"));

        // Dispara buscar() (slot privado) -> registra o callback no fake.
        QVERIFY(QMetaObject::invokeMethod(panel, "buscar"));
        QVERIFY2(static_cast<bool>(serv->cb_cartas),
                 "callback de consultarCartas não foi registrado");

        // Widget destruído ANTES do retorno da rede (cenário do F39/deleteLater).
        delete panel;

        // Com o guard QPointer o callback deve no-opar com segurança.
        // Sem o guard, tocaria m_grid liberado -> heap-use-after-free (ASan aborta).
        dominio::CartaPokemon c;
        c.nome = QStringLiteral("Charizard");
        serv->cb_cartas(QVector<dominio::CartaPokemon>{ c }, QString());

        QVERIFY2(true, "sobreviveu ao callback pós-destruição (sem use-after-free)");
    }
};

QTEST_MAIN(TestUafCallbacks)
#include "test_uaf_callbacks.moc"
