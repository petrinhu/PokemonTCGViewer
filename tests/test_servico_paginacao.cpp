// F30 — paginação automática em ServicoConsultaCartas.
//
// O serviço deve buscar todas as páginas necessárias (pageSize=250) até a
// API retornar uma página parcial (< pageSize), agregando todos os
// resultados num único callback.

#include "servico/servico_consulta_cartas.h"
#include "dominio/interfaces/i_repositorio_cartas.h"

#include <QTest>
#include <QObject>
#include <memory>

namespace {

class RepositorioFake : public dominio::IRepositorioCartas {
public:
    // Cada elemento é a "página" que será devolvida na chamada N+1.
    QVector<QVector<dominio::CartaPokemon>> respostas;
    QVector<QPair<int,int>>                 chamadas; // (pagina, tamanho)

    void buscarCartas(const QString&, int pagina, int tamanho,
        std::function<void(QVector<dominio::CartaPokemon>, QString)> cb) override
    {
        chamadas.append({pagina, tamanho});
        const int idx = pagina - 1;
        QVector<dominio::CartaPokemon> r =
            (idx >= 0 && idx < respostas.size()) ? respostas[idx]
                                                 : QVector<dominio::CartaPokemon>{};
        cb(r, {});
    }

    void buscarCartaPorId(const QString&,
        std::function<void(dominio::CartaPokemon, QString)>) override {}

    bool disponivel() const override { return true; }
};

QVector<dominio::CartaPokemon> nFakes(int n)
{
    QVector<dominio::CartaPokemon> v(n);
    for (int i = 0; i < n; ++i) v[i].id = QString::number(i);
    return v;
}

} // anon

class TestServicoPaginacao : public QObject {
    Q_OBJECT
private slots:
    // F30 RED — uma única chamada quando a primeira página vem parcial.
    void paginaUnica_paraSeRespostaMenorQuePageSize();

    // F30 RED — duas chamadas quando 1ª página vem cheia (250) e 2ª parcial.
    void duasPaginas_concatenaResultados();

    // F30 RED — termo sem resultados retorna vetor vazio em uma chamada.
    void semResultados_naoExtrapola();
};

void TestServicoPaginacao::paginaUnica_paraSeRespostaMenorQuePageSize()
{
    auto repo = std::make_shared<RepositorioFake>();
    repo->respostas = { nFakes(50) };
    servico::ServicoConsultaCartas servico(repo);

    QVector<dominio::CartaPokemon> resultado;
    QString erro = QStringLiteral("nao-chamado");
    servico.consultarCartas("x",
        [&](QVector<dominio::CartaPokemon> r, QString e) { resultado = r; erro = e; });

    QCOMPARE(repo->chamadas.size(), 1);
    QCOMPARE(repo->chamadas[0].first,  1);
    QCOMPARE(repo->chamadas[0].second, 250);
    QCOMPARE(resultado.size(), 50);
    QVERIFY(erro.isEmpty());
}

void TestServicoPaginacao::duasPaginas_concatenaResultados()
{
    auto repo = std::make_shared<RepositorioFake>();
    repo->respostas = { nFakes(250), nFakes(50) };
    servico::ServicoConsultaCartas servico(repo);

    QVector<dominio::CartaPokemon> resultado;
    servico.consultarCartas("x",
        [&](QVector<dominio::CartaPokemon> r, QString) { resultado = r; });

    QCOMPARE(repo->chamadas.size(), 2);
    QCOMPARE(repo->chamadas[0], qMakePair(1, 250));
    QCOMPARE(repo->chamadas[1], qMakePair(2, 250));
    QCOMPARE(resultado.size(), 300);
}

void TestServicoPaginacao::semResultados_naoExtrapola()
{
    auto repo = std::make_shared<RepositorioFake>();
    repo->respostas = { {} };
    servico::ServicoConsultaCartas servico(repo);

    QVector<dominio::CartaPokemon> resultado{1};
    servico.consultarCartas("x",
        [&](QVector<dominio::CartaPokemon> r, QString) { resultado = r; });

    QCOMPARE(repo->chamadas.size(), 1);
    QCOMPARE(resultado.size(), 0);
}

QTEST_APPLESS_MAIN(TestServicoPaginacao)
#include "test_servico_paginacao.moc"
