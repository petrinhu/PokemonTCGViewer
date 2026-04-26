#pragma once

#include "dominio/criterios_busca.h"
#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCompleter>
#include <QStringListModel>
#include <QVector>
#include <QPointer>
#include <memory>

class QLayout;

namespace apresentacao {

class GridCartas;

class AbaPesquisa : public QWidget {
    Q_OBJECT
public:
    explicit AbaPesquisa(
        std::shared_ptr<dominio::IServicoConsultaCartas> servico,
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
        QWidget* parent = nullptr
    );

    // Chamado pela JanelaPrincipal quando a busca vem da tela inicial
    void pesquisarExterno(const QString& consulta);

    // F34.2 — disparada pelo DialogoBuscaAvancada via signal aplicar.
    void pesquisarComCriterios(const dominio::CriteriosBusca& criterios);

signals:
    void cartaSelecionada(const dominio::CartaPokemon& carta);

private slots:
    void pesquisar();
    void pararBusca();
    void aplicarFiltros();

private:
    void configurarLayout();
    void mostrarStatus(const QString& mensagem, bool erro);
    QLayout* criarBarraBusca();
    QLayout* criarChipsFiltro();

    std::shared_ptr<dominio::IServicoConsultaCartas> m_servico;
    dominio::IClienteHttp&                           m_cliente;
    dominio::IGerenciadorCache&                      m_cache;

    QLineEdit*        m_campo_pesquisa{nullptr};
    QCompleter*       m_completer{nullptr};
    QStringListModel* m_modelo_completer{nullptr};
    QPushButton* m_btn_buscar{nullptr};
    QPushButton* m_btn_stop{nullptr};
    QPushButton* m_btn_reload{nullptr};
    QPushButton* m_btn_avancada{nullptr};
    QLabel*      m_lbl_status{nullptr};
    GridCartas*  m_grid{nullptr};

    // Chips de filtro (toggleáveis) — Pokémon
    QPushButton* m_filtro_ex{nullptr};
    QPushButton* m_filtro_mega{nullptr};
    QPushButton* m_filtro_gx{nullptr};
    QPushButton* m_filtro_v{nullptr};
    QPushButton* m_filtro_single{nullptr};

    // Chips Trainer
    QPushButton* m_filtro_item{nullptr};
    QPushButton* m_filtro_apoiador{nullptr};
    QPushButton* m_filtro_estadio{nullptr};
    QPushButton* m_filtro_equipamento{nullptr};
    QPushButton* m_filtro_acespec{nullptr};

    // Chips Energia
    QPushButton* m_filtro_energia_basica{nullptr};
    QPushButton* m_filtro_energia_especial{nullptr};

    // Resultados brutos da última busca
    QVector<dominio::CartaPokemon> m_cartas_atuais;

    // Critérios derivados dos chips toggleáveis (F34.1) — usado por
    // aplicarFiltros() para delegar ao filtros_client do domínio puro.
    dominio::CriteriosBusca m_criterios;
};

} // namespace apresentacao
