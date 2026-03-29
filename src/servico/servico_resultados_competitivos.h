#pragma once

#include "dominio/interfaces/i_repositorio_resultados.h"

#include <memory>
#include <functional>
#include <QVector>
#include <QString>

namespace servico {

class ServicoResultadosCompetitivos {
public:
    explicit ServicoResultadosCompetitivos(
        std::shared_ptr<dominio::IRepositorioResultados> repositorio
    );

    void buscarResultados(
        const QString& nome_carta,
        int limite,
        std::function<void(QVector<dominio::ResultadoCompetitivo>, QString)> callback
    );

private:
    std::shared_ptr<dominio::IRepositorioResultados> m_repositorio;
};

} // namespace servico
