#include "serializador_ptcgl.h"

#include <QRegularExpression>
#include <QStringList>

namespace servico {

namespace {
QString supertipoDoRotulo(const QString& rotulo) {
    if (rotulo == QStringLiteral("Pokémon")) return QStringLiteral("Pokémon");
    if (rotulo == QStringLiteral("Trainer")) return QStringLiteral("Trainer");
    return QStringLiteral("Energy");
}
} // anon

QString SerializadorPtcgl::emitir(const dominio::Deck& deck) const
{
    QStringList linhasPokemon, linhasTrainer, linhasEnergy;
    int totPokemon = 0, totTrainer = 0, totEnergy = 0;

    for (const auto& it : deck.itens) {
        const QString linha = QString("%1 %2 %3 %4")
            .arg(it.quantidade).arg(it.nome, it.set_ptcgo, it.numero);
        if (it.supertipo == QStringLiteral("Pokémon"))
            { linhasPokemon << linha; totPokemon += it.quantidade; }
        else if (it.supertipo == QStringLiteral("Trainer"))
            { linhasTrainer << linha; totTrainer += it.quantidade; }
        else
            { linhasEnergy << linha; totEnergy += it.quantidade; }
    }

    QStringList saida;
    if (!linhasPokemon.isEmpty()) {
        saida << QString("Pokémon: %1").arg(totPokemon);
        saida += linhasPokemon;
        saida << QString();
    }
    if (!linhasTrainer.isEmpty()) {
        saida << QString("Trainer: %1").arg(totTrainer);
        saida += linhasTrainer;
        saida << QString();
    }
    if (!linhasEnergy.isEmpty()) {
        saida << QString("Energy: %1").arg(totEnergy);
        saida += linhasEnergy;
        saida << QString();
    }
    saida << QString("Total Cards: %1").arg(totPokemon + totTrainer + totEnergy);
    saida << QString();
    return saida.join("\n");
}

dominio::ResultadoParsePtcgl SerializadorPtcgl::parsear(const QString& texto) const
{
    dominio::Deck deck;
    deck.nome = QStringLiteral("Importado");

    static const QRegularExpression reCabecalho(R"(^(Pokémon|Trainer|Energy):\s*\d+\s*$)");
    static const QRegularExpression reItem(R"(^(\d+)\s+(.+?)\s+([A-Z0-9]+)\s+([A-Za-z0-9]+)\s*$)");
    static const QRegularExpression reTotal(R"(^Total Cards:\s*\d+\s*$)");

    QString supertipoAtual = QStringLiteral("Pokémon");
    const QStringList linhas = texto.split('\n');
    for (int i = 0; i < linhas.size(); ++i) {
        const QString linha = linhas[i].trimmed();
        if (linha.isEmpty()) continue;
        if (auto m = reCabecalho.match(linha); m.hasMatch()) {
            supertipoAtual = supertipoDoRotulo(m.captured(1));
            continue;
        }
        if (reTotal.match(linha).hasMatch()) continue;

        auto m = reItem.match(linha);
        if (!m.hasMatch())
            return dominio::ErroParsePtcgl{ i + 1,
                QStringLiteral("linha não reconhecida: ") + linha };

        dominio::DeckItem it;
        it.carta_id_api  = m.captured(3).toLower() + "-" + m.captured(4);
        it.quantidade    = qBound(1, m.captured(1).toInt(), 60);  // AUD-SEC-7: clamp [1,60]
        it.nome          = m.captured(2).trimmed();
        it.set_ptcgo     = m.captured(3);
        it.numero        = m.captured(4);
        it.supertipo     = supertipoAtual;
        it.subtipo_basic = (supertipoAtual == QStringLiteral("Energy")
                            && it.set_ptcgo == QStringLiteral("SVE"));
        deck.itens.append(it);
    }
    return deck;
}

} // namespace servico
