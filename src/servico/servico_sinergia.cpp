#include "servico_sinergia.h"

#include "dominio/entidades/regulamentos.h"

#include <QHash>
#include <QSet>
#include <cmath>

namespace servico {

ServicoSinergia::ServicoSinergia(
    std::shared_ptr<dominio::IRepositorioResultados> repo_resultados,
    std::shared_ptr<dominio::IServicoConsultaCartas> servico_consulta)
    : m_repo_resultados(std::move(repo_resultados))
    , m_servico_consulta(std::move(servico_consulta))
{}

void ServicoSinergia::sugerir(
    const dominio::ParametrosSinergia& parametros,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    if (parametros.carta_ids_pivots.isEmpty()) {
        callback({}, QStringLiteral("Marque ao menos 1 pivot."));
        return;
    }

    std::weak_ptr<ServicoSinergia> weak_self = shared_from_this();
    auto chaves_pivots = std::make_shared<QHash<QString, QString>>();
    auto recebidos     = std::make_shared<int>(0);
    const int total    = parametros.carta_ids_pivots.size();

    for (const auto& id_pivot : parametros.carta_ids_pivots) {
        m_servico_consulta->consultarCartaPorId(id_pivot,
            [weak_self, parametros, callback, chaves_pivots, recebidos, total, id_pivot]
            (dominio::CartaPokemon c, QString)
        {
            auto self = weak_self.lock();
            if (!self) return;

            if (!c.id.isEmpty()) {
                const QString chave = (!c.colecao_ptcgo.isEmpty() && !c.numero.isEmpty())
                    ? c.colecao_ptcgo + "/" + c.numero
                    : c.nome;
                chaves_pivots->insert(id_pivot, chave);
            }
            ++(*recebidos);
            if (*recebidos < total) return;

            if (chaves_pivots->size() < total) {
                callback({}, QStringLiteral("Nao consegui resolver os pivots."));
                return;
            }
            self->buscarAmostrasEAgrega(parametros, *chaves_pivots, callback);
        });
    }
}

void ServicoSinergia::buscarAmostrasEAgrega(
    const dominio::ParametrosSinergia& parametros,
    const QHash<QString, QString>& chaves_pivots,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    std::weak_ptr<ServicoSinergia> weak_self = shared_from_this();
    auto resultados_por_pivot =
        std::make_shared<QHash<QString, QVector<dominio::ResultadoCompetitivo>>>();
    auto recebidos = std::make_shared<int>(0);
    auto abortado  = std::make_shared<bool>(false);
    const int total = chaves_pivots.size();
    const int limite_busca = 80;

    for (auto it = chaves_pivots.cbegin(); it != chaves_pivots.cend(); ++it) {
        const QString id_pivot = it.key();
        const QString chave    = it.value();

        m_repo_resultados->buscarResultadosPorCarta(chave, limite_busca,
            [weak_self, parametros, callback, resultados_por_pivot,
             recebidos, abortado, total, id_pivot, chave]
            (QVector<dominio::ResultadoCompetitivo> resultados, QString erro)
        {
            auto self = weak_self.lock();
            if (!self) return;

            if (*abortado) return;
            if (!erro.isEmpty()) {
                *abortado = true;
                callback({}, QStringLiteral("Falha ao consultar Limitless: ") + erro);
                return;
            }
            if (resultados.isEmpty()) {
                *abortado = true;
                callback({}, QStringLiteral("Nao encontrei o pivot '") + chave
                    + QStringLiteral("' em torneios indexados."));
                return;
            }
            resultados_por_pivot->insert(id_pivot, resultados);
            ++(*recebidos);
            if (*recebidos < total) return;

            QSet<QString> intersecao;
            bool primeiro = true;
            QHash<QString, int> colocacao_por_deck;
            for (auto it2 = resultados_por_pivot->cbegin();
                 it2 != resultados_por_pivot->cend(); ++it2)
            {
                QSet<QString> ids_deck;
                for (const auto& r : it2.value()) {
                    ids_deck.insert(r.deck_id);
                    if (!colocacao_por_deck.contains(r.deck_id) ||
                        r.colocacao < colocacao_por_deck.value(r.deck_id))
                        colocacao_por_deck[r.deck_id] = r.colocacao;
                }
                if (primeiro) { intersecao = ids_deck; primeiro = false; }
                else intersecao &= ids_deck;
            }
            if (intersecao.isEmpty()) {
                callback({}, QStringLiteral(
                    "Nenhum deck de torneio contem esses pivots juntos. "
                    "Reduza o numero de pivots ou troque a combinacao."));
                return;
            }

            QVector<QPair<int, QString>> ordenados;
            for (const auto& deck_id : intersecao)
                ordenados.append({ colocacao_por_deck.value(deck_id, 9999), deck_id });
            std::sort(ordenados.begin(), ordenados.end());
            if (ordenados.size() > parametros.amostra_alvo)
                ordenados.resize(parametros.amostra_alvo);

            self->baixarEAgrega(parametros, ordenados, callback);
        });
    }
}

void ServicoSinergia::baixarEAgrega(
    const dominio::ParametrosSinergia& parametros,
    const QVector<QPair<int, QString>>& deck_ids_ordenados,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    std::weak_ptr<ServicoSinergia> weak_self = shared_from_this();
    auto decks_coletados = std::make_shared<QVector<QPair<int, dominio::Deck>>>();
    auto recebidos       = std::make_shared<int>(0);
    const int total      = deck_ids_ordenados.size();

    for (const auto& [colocacao, deck_id] : deck_ids_ordenados) {
        m_repo_resultados->baixarDeck(deck_id,
            [weak_self, parametros, callback, decks_coletados, recebidos, total, colocacao]
            (dominio::Deck d, QString)
        {
            auto self = weak_self.lock();
            if (!self) return;

            if (!d.itens.isEmpty()) decks_coletados->append({ colocacao, d });
            ++(*recebidos);
            if (*recebidos < total) return;

            if (decks_coletados->isEmpty()) {
                callback({}, QStringLiteral("Falha ao baixar todas as decklists."));
                return;
            }

            QSet<QString> chaves_unicas;
            for (const auto& [_pos, deck] : *decks_coletados)
                for (const auto& item : deck.itens)
                    chaves_unicas.insert(item.set_ptcgo + "/" + item.numero);

            self->enriquecerEFinaliza(parametros, *decks_coletados, chaves_unicas, callback);
        });
    }
}

void ServicoSinergia::enriquecerEFinaliza(
    const dominio::ParametrosSinergia& parametros,
    const QVector<QPair<int, dominio::Deck>>& decks,
    const QSet<QString>& chaves_unicas,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    std::weak_ptr<ServicoSinergia> weak_self = shared_from_this();
    auto metadata  = std::make_shared<QHash<QString, dominio::CartaPokemon>>();
    auto recebidos = std::make_shared<int>(0);
    const int total = chaves_unicas.size();
    if (total == 0) {
        callback({}, QStringLiteral("Decks baixados sem cartas reconheciveis."));
        return;
    }

    auto decks_snap = std::make_shared<QVector<QPair<int, dominio::Deck>>>(decks);

    for (const auto& chave : chaves_unicas) {
        const QStringList partes = chave.split("/");
        if (partes.size() != 2) {
            ++(*recebidos);
            if (*recebidos == total) {
                auto self = weak_self.lock();
                if (self) self->finaliza(parametros, *decks_snap, *metadata, callback);
            }
            continue;
        }
        const QString set_p = partes[0];
        const QString num   = partes[1];
        const QString q     = QStringLiteral("set.ptcgoCode:") + set_p
                            + QStringLiteral(" number:") + num;

        m_servico_consulta->consultarCartas(q,
            [weak_self, parametros, decks_snap, metadata, recebidos, total, chave, callback]
            (QVector<dominio::CartaPokemon> cs, QString)
        {
            auto self = weak_self.lock();
            if (!self) return;

            if (!cs.isEmpty()) metadata->insert(chave, cs.first());
            ++(*recebidos);
            if (*recebidos == total)
                self->finaliza(parametros, *decks_snap, *metadata, callback);
        });
    }
}

void ServicoSinergia::finaliza(
    const dominio::ParametrosSinergia& parametros,
    const QVector<QPair<int, dominio::Deck>>& decks,
    const QHash<QString, dominio::CartaPokemon>& metadata,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    auto sugs = rankear(decks, parametros.carta_ids_pivots, parametros, metadata);
    if (sugs.isEmpty()) {
        callback({}, QStringLiteral(
            "Nenhuma carta acima do limite minimo apos filtros. "
            "Tente reduzir o numero de pivots ou trocar o formato."));
        return;
    }
    callback(sugs, QString{});
}

double ServicoSinergia::pesoColocacao(int colocacao) {
    if (colocacao <= 0 || colocacao >= 64) return 0.0;
    return std::max(0.0, 1.0 - std::log2(static_cast<double>(colocacao)) / std::log2(64.0));
}

QVector<dominio::SugestaoSinergia> ServicoSinergia::rankear(
    const QVector<QPair<int, dominio::Deck>>& amostra,
    const QStringList& carta_ids_pivots,
    const dominio::ParametrosSinergia& parametros,
    const QHash<QString, dominio::CartaPokemon>& metadata)
{
    if (amostra.isEmpty()) return {};

    double soma_pesos = 0.0;
    for (const auto& [colocacao, _deck] : amostra)
        soma_pesos += pesoColocacao(colocacao);
    if (soma_pesos <= 0.0) return {};

    struct Agregado {
        double  soma_score = 0.0;
        int     contagem_decks = 0;
        int     soma_copias = 0;
        QString nome_qualquer;
    };
    QHash<QString, Agregado> agregados;

    for (const auto& [colocacao, deck] : amostra) {
        const double peso = pesoColocacao(colocacao);
        for (const auto& it : deck.itens) {
            const QString chave = it.set_ptcgo + "/" + it.numero;
            auto& a = agregados[chave];
            a.soma_score      += peso;
            a.contagem_decks  += 1;
            a.soma_copias     += it.quantidade;
            if (a.nome_qualquer.isEmpty()) a.nome_qualquer = it.nome;
        }
    }

    const int N = amostra.size();
    QSet<QString> pivots_set(carta_ids_pivots.begin(), carta_ids_pivots.end());
    const auto& reg_marks = dominio::regMarksParaFormato(parametros.formato);
    const auto& bans      = dominio::bansParaFormato(parametros.formato);

    QVector<dominio::SugestaoSinergia> resultado;
    for (auto it = agregados.cbegin(); it != agregados.cend(); ++it) {
        const auto& chave = it.key();
        const auto& a     = it.value();

        dominio::CartaPokemon carta;
        if (metadata.contains(chave)) carta = metadata.value(chave);
        else continue;

        if (pivots_set.contains(carta.id)) continue;

        const bool basica = carta.supertipo == "Energy"
                         && carta.subtipos.contains("Basic");
        if (basica) continue;

        const double freq = static_cast<double>(a.contagem_decks) / N;
        if (freq < parametros.threshold_min) continue;

        if (parametros.formato != dominio::FormatoLegal::SemFiltro) {
            if (!reg_marks.contains(carta.regulation_mark)) continue;
            if (bans.contains(carta.id)) continue;
        }

        dominio::SugestaoSinergia s;
        s.carta         = carta;
        s.score         = a.soma_score / soma_pesos;
        s.freq_decks    = freq;
        s.copias_medio  = static_cast<double>(a.soma_copias) / a.contagem_decks;
        resultado.append(s);
    }

    std::sort(resultado.begin(), resultado.end(),
              [](const auto& a, const auto& b) { return a.score > b.score; });
    if (resultado.size() > parametros.top_n)
        resultado.resize(parametros.top_n);
    return resultado;
}

} // namespace servico
