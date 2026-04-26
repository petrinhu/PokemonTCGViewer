#pragma once

#include <QObject>
#include <QStringList>

// F37: singleton para notificar mudanças na janela Standard de regulação.
// Emitido pelo DialogoConfiguracoes quando o usuário muda marca atual ou
// quantidade de anteriores válidas. Consumido por F34c (filtro de regulação
// na AbaPesquisa) para re-aplicar o filtro automaticamente.
namespace apresentacao::rotacao {

class Notificador : public QObject {
    Q_OBJECT
public:
    static Notificador& instancia();

    void emitirJanelaMudou(const QStringList& janela) { emit janelaMudou(janela); }

signals:
    void janelaMudou(const QStringList& janela);

private:
    Notificador() = default;
    Q_DISABLE_COPY_MOVE(Notificador)
};

// Lê a janela atual a partir do QSettings (rotação atual + N anteriores).
// Usado por consumidores que precisam do estado inicial sem esperar o sinal.
[[nodiscard]] QStringList janelaAtualDoSettings();

}  // namespace apresentacao::rotacao
