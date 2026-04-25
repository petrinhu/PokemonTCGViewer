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
    const dominio::ParametrosSinergia&,
    std::function<void(QVector<dominio::SugestaoSinergia>, QString)> callback)
{
    callback({}, QStringLiteral("nao implementado"));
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
