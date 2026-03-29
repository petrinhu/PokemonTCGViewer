#include "servico_resultados_competitivos.h"

namespace servico {

ServicoResultadosCompetitivos::ServicoResultadosCompetitivos(
    std::shared_ptr<dominio::IRepositorioResultados> repositorio)
    : m_repositorio(std::move(repositorio))
{}

void ServicoResultadosCompetitivos::buscarResultados(
    const QString& nome_carta,
    int limite,
    std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback)
{
    m_repositorio->buscarResultadosPorCarta(nome_carta, limite, callback);
}

} // namespace servico
