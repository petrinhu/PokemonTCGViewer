#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_cliente_http.h"

#include <QWidget>
#include <QScrollArea>
#include <QHBoxLayout>

namespace apresentacao {

class StripCartasDeck : public QWidget {
    Q_OBJECT
public:
    explicit StripCartasDeck(dominio::IClienteHttp& cliente,
                              dominio::IGerenciadorCache& cache,
                              QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck);

signals:
    void cartaClicada(const QString& carta_id_api);

private:
    dominio::IClienteHttp&      m_cliente;
    dominio::IGerenciadorCache& m_cache;
    QScrollArea*                m_scroll{nullptr};
    QWidget*                    m_container{nullptr};
    QHBoxLayout*                m_linha{nullptr};

    void limpar();
};

} // namespace apresentacao
