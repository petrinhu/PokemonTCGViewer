#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "infraestrutura/rede/cliente_http.h"
#include "infraestrutura/cache/gerenciador_cache_cartas.h"

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVector>
#include <QStringList>
#include <QPointer>
#include <QTimer>
#include <functional>
#include <memory>

namespace apresentacao {

// Widget de grade de cartas com lazy loading de imagens e loading indicator real.
class GridCartas : public QWidget {
    Q_OBJECT
public:
    explicit GridCartas(
        infraestrutura::ClienteHttp& cliente,
        infraestrutura::GerenciadorCacheCartas& cache,
        QWidget* parent = nullptr
    );
    explicit GridCartas(QWidget* parent = nullptr);

    void exibirCartas(const QVector<dominio::CartaPokemon>& cartas);
    void limpar();
    void mostrarCarregando(const QString& mensagem = "Buscando cartas...");
    void esconderCarregando();

signals:
    void cartaClicada(const dominio::CartaPokemon& carta);

private:
    void initLayout();
    void carregarImagem(
        const QString& url,
        QLabel* label,
        const dominio::CartaPokemon& carta
    );
    void tentarFormatos(
        const QStringList& urls,
        QPointer<QLabel> label,
        int gen
    );
    void atualizarProgresso();

    infraestrutura::ClienteHttp*            m_cliente{nullptr};
    infraestrutura::GerenciadorCacheCartas* m_cache{nullptr};

    QScrollArea* m_scroll{nullptr};
    QWidget*     m_container{nullptr};
    QGridLayout* m_grid_layout{nullptr};

    // Loading overlay
    QWidget* m_overlay{nullptr};
    QLabel*  m_lbl_loading{nullptr};
    QTimer*  m_timer_spinner{nullptr};
    int      m_spinner_frame{0};

    // Progresso real de imagens
    int m_imagens_total{0};
    int m_imagens_carregadas{0};
    int m_geracao{0};

    static constexpr int LARGURA_CARD = 200;
    static constexpr int ALTURA_CARD  = 280;
    static constexpr int COLUNAS      = 5;
};

} // namespace apresentacao
