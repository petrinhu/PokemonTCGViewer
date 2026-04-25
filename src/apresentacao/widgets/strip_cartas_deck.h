#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_cliente_http.h"

#include <QWidget>
#include <QScrollArea>
#include <QHBoxLayout>

namespace apresentacao {

class StripCartasDeck : public QWidget {
    Q_OBJECT
public:
    explicit StripCartasDeck(dominio::IRepositorioCartas& repo_cartas,
                              dominio::IClienteHttp& cliente,
                              dominio::IGerenciadorCache& cache,
                              QWidget* parent = nullptr);

    void atualizar(const dominio::Deck& deck);

signals:
    void cartaClicada(const QString& carta_id_api);

private:
    dominio::IRepositorioCartas& m_repo_cartas;
    dominio::IClienteHttp&       m_cliente;
    dominio::IGerenciadorCache&  m_cache;
    QScrollArea*                 m_scroll{nullptr};
    QWidget*                     m_container{nullptr};
    QHBoxLayout*                 m_linha{nullptr};

    void limpar();
    void carregarImagemMini(QPointer<QWidget> mini_widget,
                             const QString& url_imagem,
                             std::function<void(const QPixmap&)> setter);
};

} // namespace apresentacao
