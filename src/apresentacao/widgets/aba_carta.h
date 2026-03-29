#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "servico/servico_consulta_cartas.h"
#include "servico/servico_resultados_competitivos.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"
#include "apresentacao/widgets/painel_detalhe_carta.h"
#include "apresentacao/widgets/painel_resultados_torneios.h"

#include <QWidget>
#include <QLabel>
#include <memory>

namespace apresentacao {

class AbaCarta : public QWidget {
    Q_OBJECT
public:
    explicit AbaCarta(
        const dominio::CartaPokemon& carta,
        std::shared_ptr<servico::ServicoConsultaCartas> servico_cartas,
        std::shared_ptr<servico::ServicoResultadosCompetitivos> servico_resultados,
        infraestrutura::ClienteHttp& cliente,
        infraestrutura::GerenciadorCacheCartas& cache,
        QWidget* parent = nullptr
    );

    const QString& idCarta() const { return m_carta.id; }

private:
    void configurarLayout();
    void carregarDetalhesCarta();
    void carregarResultados();
    void mostrarStatus(const QString& mensagem, bool erro);

    dominio::CartaPokemon                                     m_carta;
    std::shared_ptr<servico::ServicoConsultaCartas>           m_servico_cartas;
    std::shared_ptr<servico::ServicoResultadosCompetitivos>   m_servico_resultados;
    infraestrutura::ClienteHttp&                              m_cliente;
    infraestrutura::GerenciadorCacheCartas&                   m_cache;

    QLabel*                   m_lbl_status{nullptr};
    PainelDetalheCarta*       m_painel_detalhe{nullptr};
    PainelResultadosTorneios* m_painel_resultados{nullptr};
};

} // namespace apresentacao
