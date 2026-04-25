#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "servico/servico_consulta_cartas.h"
#include "servico/servico_resultados_competitivos.h"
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
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
        std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
        std::shared_ptr<dominio::IServicoDeckbuilder> servico_deckbuilder,
        QWidget* parent = nullptr
    );

    const QString& idCarta() const { return m_carta.id; }

private slots:
    void aoClicarAdicionarADeck();

private:
    void configurarLayout();
    void carregarDetalhesCarta();
    void carregarResultados();
    void mostrarStatus(const QString& mensagem, bool erro);

    dominio::CartaPokemon                                     m_carta;
    std::shared_ptr<servico::ServicoConsultaCartas>           m_servico_cartas;
    std::shared_ptr<servico::ServicoResultadosCompetitivos>   m_servico_resultados;
    dominio::IClienteHttp&                                    m_cliente;
    dominio::IGerenciadorCache&                               m_cache;
    std::shared_ptr<dominio::IRepositorioDecks>               m_repo_decks;
    std::shared_ptr<dominio::IServicoDeckbuilder>             m_servico_deckbuilder;

    QLabel*                   m_lbl_status{nullptr};
    PainelDetalheCarta*       m_painel_detalhe{nullptr};
    PainelResultadosTorneios* m_painel_resultados{nullptr};
};

} // namespace apresentacao
