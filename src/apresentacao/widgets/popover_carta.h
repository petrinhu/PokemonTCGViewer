#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>

namespace apresentacao {

class PopoverCarta : public QWidget {
    Q_OBJECT
public:
    explicit PopoverCarta(dominio::IGerenciadorCache& cache, QWidget* parent = nullptr);

    void definirCarta(const dominio::CartaPokemon& carta,
                      int quantidade_no_deck, bool eh_basica);

signals:
    void adicionar(const dominio::CartaPokemon& carta);
    void remover(const dominio::CartaPokemon& carta);

private:
    dominio::IGerenciadorCache& m_cache;
    dominio::CartaPokemon       m_carta;
    QLabel*                     m_imagem{nullptr};
    QLabel*                     m_titulo{nullptr};
    QLabel*                     m_stats{nullptr};
    QPushButton*                m_btn_adicionar{nullptr};
    QPushButton*                m_btn_remover{nullptr};
};

} // namespace apresentacao
