#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QWidget>
#include <QLabel>
#include <QPixmap>
#include <QStringList>

namespace apresentacao {

class PainelDetalheCarta : public QWidget {
    Q_OBJECT
public:
    explicit PainelDetalheCarta(
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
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

    void renderizarStats(const dominio::CartaPokemon& carta, QString& html) const;
    void renderizarHabilidades(const dominio::CartaPokemon& carta, QString& html) const;
    void renderizarAtaques(const dominio::CartaPokemon& carta, QString& html) const;
    void renderizarRegras(const dominio::CartaPokemon& carta, QString& html) const;
    static QString iconesCustoHtml(const QStringList& custo, int tamanho);
    static QString pixmapUri(const QString& recurso, int w, int h);

    dominio::IClienteHttp&      m_cliente;
    dominio::IGerenciadorCache& m_cache;

    QLabel*  m_imagem{nullptr};
    QLabel*  m_titulo{nullptr};
    QLabel*  m_dados{nullptr};
    QPixmap  m_pixmap_zoom;

    static constexpr int LARGURA_IMAGEM        = 260;
    static constexpr int ALTURA_IMAGEM         = 360;
    static constexpr int TAMANHO_ICONE_GRANDE  = 16;
    static constexpr int TAMANHO_ICONE_PEQUENO = 14;
};

} // namespace apresentacao
