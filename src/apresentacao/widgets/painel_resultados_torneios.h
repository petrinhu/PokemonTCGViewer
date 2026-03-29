#pragma once

#include "dominio/entidades/resultado_competitivo.h"

#include <QWidget>
#include <QTableWidget>
#include <QVector>

namespace apresentacao {

class PainelResultadosTorneios : public QWidget {
    Q_OBJECT
public:
    explicit PainelResultadosTorneios(QWidget* parent = nullptr);

    void exibirResultados(const QVector<dominio::ResultadoCompetitivo>& resultados);
    void exibirCarregando();
    void exibirErro(const QString& mensagem);

private:
    void configurarLayout();

    QTableWidget* m_tabela{nullptr};

    static constexpr int LINHAS_VISIVEIS = 5;
    static constexpr int ALTURA_LINHA    = 36;
};

} // namespace apresentacao
