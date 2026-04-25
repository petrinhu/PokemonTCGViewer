#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <memory>

namespace apresentacao {

class GridCartas;

// Widget composto: campo de busca + botão + grid de resultados.
// Encapsula a interação com IServicoConsultaCartas para uso no deckbuilder.
class PainelBuscaCartas : public QWidget {
    Q_OBJECT
public:
    explicit PainelBuscaCartas(
        std::shared_ptr<dominio::IServicoConsultaCartas> servico,
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
        QWidget* parent = nullptr);

signals:
    void cartaClicada(const dominio::CartaPokemon& carta);

private slots:
    void buscar();

private:
    std::shared_ptr<dominio::IServicoConsultaCartas> m_servico;
    dominio::IClienteHttp&      m_cliente;
    dominio::IGerenciadorCache& m_cache;
    QLineEdit*                  m_campo{nullptr};
    QPushButton*                m_btn{nullptr};
    GridCartas*                 m_grid{nullptr};
};

} // namespace apresentacao
