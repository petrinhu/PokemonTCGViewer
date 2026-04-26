#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_servico_consulta_cartas.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_gerenciador_cache.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_servico_sinergia.h"
#include "servico/exportador_pdf_decklist.h"

#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QAction>
#include <QSpinBox>
#include <QTimer>
#include <QHash>
#include <memory>

namespace apresentacao {

class PainelBuscaCartas;
class PainelListaDeck;
class PainelSinergia;
class StripCartasDeck;
class PopoverCarta;

class AbaDeckbuilder : public QWidget {
    Q_OBJECT
public:
    explicit AbaDeckbuilder(
        const QString& deck_id,
        std::shared_ptr<dominio::IRepositorioDecks> repo_decks,
        std::shared_ptr<dominio::IServicoDeckbuilder> servico,
        std::shared_ptr<dominio::IRepositorioCartas> repo_cartas,
        std::shared_ptr<dominio::ISerializadorPtcgl> serializador,
        std::shared_ptr<dominio::IServicoConsultaCartas> servico_consulta,
        std::shared_ptr<dominio::IServicoSinergia> servico_sinergia,
        dominio::IClienteHttp& cliente,
        dominio::IGerenciadorCache& cache,
        QWidget* parent = nullptr
    );

    QString nomeDeck() const;
    QString deckId() const { return m_deck_id; }

signals:
    void nomeAlterado(const QString& novo);
    // Emitido após confirmação de delete; JanelaPrincipal usa para fechar
    // a aba e remover do tab widget.
    void deckDeletado(const QString& deck_id);

public:

    // F39: chamáveis de fora (menu/toolbar TCG > Exportar deck).
    void abrirMenuExportar();
    void exportarPdf();   // dispara o mesmo fluxo do menu "Salvar PDF…"

    // Pontos de teste expostos: simulam interação do usuário sem rede.
    // simularAdicionarCarta retorna o ResultadoAdicao do serviço para que
    // a UI possa exibir feedback quando o limite de 4 é violado.
    dominio::ResultadoAdicao simularAdicionarCarta(const dominio::CartaPokemon& carta);
    void simularEditarNome(const QString& novo);
    void simularClicarBotaoDeletar();
    void simularAlternarPivot(const QString& carta_id_api, bool marcar);
    void simularClicarSugerir();

    // F38: hooks para teste do fluxo "Deletar selecionadas".
    // simularConfirmarDeletarSelecionadas bypassa o QMessageBox e simula a
    // resposta do usuário direto (true = Yes, false = No).
    void simularAlternarSelecao(const QString& carta_id_api, bool marcar);
    void simularConfirmarDeletarSelecionadas(bool confirmar);

private:
    void configurarLayout();
    void rerenderizar();
    void agendarSave();
    void salvar();
    void salvarDeckEmPdf();

    // Pré-cacheia em memória a CartaPokemon (com URL real) para cada item
    // do deck. Acelera popover via clique na lista textual e elimina
    // chamadas repetidas à API.
    void prefetchCartasDoDeck();

    // Abre o popover usando a carta resolvida. Sobrescreve `c.id` com
    // `carta_id_api` do snapshot para casar com o ServicoDeckbuilder.
    void abrirPopoverParaItem(const dominio::DeckItem& item);

    QString                                          m_deck_id;
    std::shared_ptr<dominio::IRepositorioDecks>      m_repo_decks;
    std::shared_ptr<dominio::IServicoDeckbuilder>    m_servico;
    std::shared_ptr<dominio::IRepositorioCartas>     m_repo_cartas;
    std::shared_ptr<dominio::ISerializadorPtcgl>     m_serializador;
    std::shared_ptr<dominio::IServicoConsultaCartas> m_servico_consulta;
    std::shared_ptr<dominio::IServicoSinergia>       m_servico_sinergia;
    dominio::IClienteHttp&                           m_cliente;
    dominio::IGerenciadorCache&                      m_cache;

    dominio::Deck        m_deck;
    QLineEdit*           m_campo_nome{nullptr};
    QLineEdit*           m_campo_jogador{nullptr};
    QLabel*              m_lbl_validade{nullptr};
    QToolButton*         m_btn_exportar{nullptr};
    QAction*             m_act_copiar_ptcgl{nullptr};
    QAction*             m_act_salvar_pdf{nullptr};
    QPushButton*         m_btn_deletar{nullptr};
    QPushButton*         m_btn_deletar_selecionadas{nullptr};
    QPushButton*         m_btn_toggle_sinergia{nullptr};
    PainelBuscaCartas*   m_painel_busca{nullptr};
    PainelListaDeck*     m_painel_lista{nullptr};
    PainelSinergia*      m_painel_sinergia{nullptr};
    StripCartasDeck*     m_strip{nullptr};
    PopoverCarta*        m_popover{nullptr};
    QSpinBox*            m_spin_tamanho{nullptr};
    QTimer*              m_timer_save{nullptr};

    servico::ExportadorPdfDecklist        m_exportador_pdf;

    // Cache em memória de cartas resolvidas via API (chave: "SET-NUM").
    QHash<QString, dominio::CartaPokemon> m_cartas_resolvidas;
};

} // namespace apresentacao
