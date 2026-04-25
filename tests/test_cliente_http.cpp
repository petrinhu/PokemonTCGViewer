// Testes do ClienteHttp. F29: cancelamento de requisições em vôo.
//
// Usa um QTcpServer local que aceita conexões mas nunca responde, garantindo
// que o GET fique pendente até cancelarPendentes() ser invocado.

#include "infraestrutura/rede/cliente_http.h"

#include <QTest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QEventLoop>
#include <QTimer>
#include <QObject>

class TestClienteHttp : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();

    // F29 — RED: cancelarPendentes() deve abortar GETs em vôo e fazer com que
    // o callback do GET seja invocado com erro não vazio.
    void cancelarPendentes_abortaGetEmVoo();

    // F29 — chamar cancelarPendentes() sem requisições ativas é um no-op
    // seguro (idempotência).
    void cancelarPendentes_semPendentesNaoCrasha();

private:
    QTcpServer* m_servidor{nullptr};
    quint16     m_porta{0};
};

void TestClienteHttp::initTestCase()
{
    m_servidor = new QTcpServer(this);
    QVERIFY(m_servidor->listen(QHostAddress::LocalHost, 0));
    m_porta = m_servidor->serverPort();

    // Aceita conexões e descarta — não envia nenhum byte. O GET fica pendurado.
    connect(m_servidor, &QTcpServer::newConnection, this, [this]() {
        while (auto* sock = m_servidor->nextPendingConnection()) {
            connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
            // sem write/close — segura a conexão aberta
        }
    });
}

void TestClienteHttp::cleanupTestCase()
{
    if (m_servidor) m_servidor->close();
}

void TestClienteHttp::cancelarPendentes_abortaGetEmVoo()
{
    infraestrutura::ClienteHttp cliente;

    bool    chamado = false;
    QString erroRecebido;
    cliente.get(QStringLiteral("http://127.0.0.1:%1/").arg(m_porta), {},
        [&chamado, &erroRecebido](QByteArray /*dados*/, QString erro) {
            chamado      = true;
            erroRecebido = erro;
        });

    // Dá um momento para a conexão TCP ser estabelecida antes de cancelar.
    QTest::qWait(100);
    QVERIFY2(!chamado, "callback não pode ter chegado antes do cancel");

    cliente.cancelarPendentes();

    // Aguarda até 2s pelo callback de erro.
    const auto deadline = QDateTime::currentMSecsSinceEpoch() + 2000;
    while (!chamado && QDateTime::currentMSecsSinceEpoch() < deadline)
        QTest::qWait(50);

    QVERIFY2(chamado, "callback do GET não foi invocado após cancelarPendentes");
    QVERIFY2(!erroRecebido.isEmpty(),
        "callback deveria reportar erro quando o request é abortado");
}

void TestClienteHttp::cancelarPendentes_semPendentesNaoCrasha()
{
    infraestrutura::ClienteHttp cliente;
    cliente.cancelarPendentes(); // não deve lançar nem travar
    QVERIFY(true);
}

QTEST_MAIN(TestClienteHttp)
#include "test_cliente_http.moc"
