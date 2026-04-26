#include "regulacao.h"

namespace dominio::regulacao {

QStringList calcularJanela(QChar atual, int anteriores)
{
    if (anteriores < 0) return {};
    if (!atual.isLetter()) return {};
    const QChar maiuscula = atual.toUpper();
    if (maiuscula < QChar('A') || maiuscula > QChar('Z')) return {};

    const int codigo_atual = maiuscula.unicode();
    const int codigo_inicio = std::max(int(QChar('A').unicode()),
                                       codigo_atual - anteriores);
    QStringList janela;
    janela.reserve(codigo_atual - codigo_inicio + 1);
    for (int c = codigo_inicio; c <= codigo_atual; ++c) {
        janela.append(QString(QChar(c)));
    }
    return janela;
}

QStringList calcularJanela(const QString& atual, int anteriores)
{
    if (atual.isEmpty()) return {};
    return calcularJanela(atual.at(0), anteriores);
}

QStringList marcasExpandidas()
{
    return {QStringLiteral("D"), QStringLiteral("E"), QStringLiteral("F"),
            QStringLiteral("G"), QStringLiteral("H"), QStringLiteral("I"),
            QStringLiteral("J")};
}

}  // namespace dominio::regulacao
