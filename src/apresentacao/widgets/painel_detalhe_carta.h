#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"

#include <QWidget>
#include <QLabel>
#include <QPixmap>
#include <QStringList>

namespace apresentacao {

class PainelDetalheCarta : public QWidget {
    Q_OBJECT
public:
    explicit PainelDetalheCarta(
        infraestrutura::ClienteHttp& cliente,
        infraestrutura::GerenciadorCacheCartas& cache,
        QWidget* parent = nullptr
    );

    void exibirCarta(const dominio::CartaPokemon& carta);
    void exibirCarregando();
    void exibirErro(const QString& mensagem);

private:
    void configurarLayout();
    void carregarImagem(const QString& url);
    void tentarFormatos(const QStringList& urls);
    void mostrarZoom();
    bool eventFilter(QObject* obj, QEvent* event) override;

    infraestrutura::ClienteHttp&            m_cliente;
    infraestrutura::GerenciadorCacheCartas& m_cache;

    QLabel*  m_imagem{nullptr};
    QLabel*  m_titulo{nullptr};
    QLabel*  m_dados{nullptr};
    QPixmap  m_pixmap_zoom;
};

} // namespace apresentacao
