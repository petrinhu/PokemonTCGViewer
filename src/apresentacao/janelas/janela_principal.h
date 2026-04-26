#pragma once

#include "dominio/criterios_busca.h"
#include "dominio/interfaces/i_repositorio_cartas.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_servico_deckbuilder.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_importador_limitless.h"
#include "dominio/interfaces/i_servico_sinergia.h"

#include <QMainWindow>
#include <QPointer>
#include <memory>

// Forward declarations — tipos completos só necessários no .cpp
class QStackedWidget;
class QTabWidget;
class QPushButton;
class QToolButton;
class QLabel;
class QProgressBar;
class QAction;

namespace dominio        { struct CartaPokemon; }
namespace infraestrutura {
    class GerenciadorBancoDados;
    class GerenciadorCacheCartas;
    class GerenciadorChaves;
    class ClienteHttp;
}
namespace servico        { class ServicoConsultaCartas; class ServicoResultadosCompetitivos; }

namespace apresentacao   { class AbaDecks; class AbaDeckbuilder; class AbaPesquisa; class AbaCarta; class AbaVgc; class TelaInicial; class DialogoAjuda; }

namespace apresentacao {

class JanelaPrincipal : public QMainWindow {
    Q_OBJECT
public:
    explicit JanelaPrincipal(QWidget* parent = nullptr);
    ~JanelaPrincipal() override;

    void abrirAbaCarta(const dominio::CartaPokemon& carta);

private slots:
    void fecharAba(int index);
    void abrirConfiguracoes();
    void abrirAjuda();
    void fecharAbaAtiva();
    void alternarTelaCheia();
    void exportarDeckAtualOuEscolher();
    void abrirDeckbuilderEscolhendoSeNecessario();
    void validarDeckEscolhendoSeNecessario();
    void abrirSobre();
    void abrirMenuIdioma();  // F31: QMenu de seleção rápida na toolbar

private:
    void configurarUI();
    void configurarServicos();
    void configurarBarraTitulo();
    void configurarMenuBar();
    void configurarToolBar();
    void configurarStatusBar();
    void atualizarStatusTema();
    void atualizarStatusRotacao();
    QTabWidget* criarWidgetAbas(QStackedWidget* stack);
    void ciclarTema();
    void atualizarBotaoTema();

    // Infraestrutura (owned) — todos como unique_ptr para isolamento de includes
    std::unique_ptr<infraestrutura::GerenciadorBancoDados>   m_banco;
    std::unique_ptr<infraestrutura::GerenciadorCacheCartas>  m_cache;
    std::unique_ptr<infraestrutura::GerenciadorChaves>       m_gerenciador_chaves;
    infraestrutura::ClienteHttp*                             m_cliente_http{nullptr};

    // Repositório de cartas promovido a membro para reutilização no Deckbuilder
    std::shared_ptr<dominio::IRepositorioCartas>            m_repositorio_cartas;

    // Serviços (owned via shared_ptr para DIP)
    std::shared_ptr<servico::ServicoConsultaCartas>         m_servico_cartas;
    std::shared_ptr<servico::ServicoResultadosCompetitivos> m_servico_resultados;

    // Deckbuilder (F25)
    std::shared_ptr<dominio::IRepositorioDecks>            m_repo_decks;
    std::shared_ptr<dominio::IServicoDeckbuilder>          m_servico_deckbuilder;
    std::shared_ptr<dominio::ISerializadorPtcgl>           m_serializador_ptcgl;
    std::shared_ptr<dominio::IImportadorLimitless>         m_importador_limitless;
    std::shared_ptr<dominio::IServicoSinergia>             m_servico_sinergia;
    apresentacao::AbaDecks*                                m_aba_decks{nullptr};
    apresentacao::AbaVgc*                                  m_aba_vgc{nullptr};
    apresentacao::AbaPesquisa*                             m_aba_pesquisa{nullptr};
    apresentacao::AbaCarta*                                m_aba_carta{nullptr};
    apresentacao::AbaDeckbuilder*                          m_aba_deckbuilder{nullptr};

    void mostrarTelaInicial();
    void mostrarAbas();
    void mostrarModoVgc();
    void mostrarDecks();
    void abrirAbaPesquisa(const QString& consulta);
    void abrirAbaPesquisaComCriterios(const dominio::CriteriosBusca& criterios);
    void abrirNovaAbaInicial();
    void abrirDeckPorId(const QString& deck_id);

    // UI
    QWidget*        m_barra_titulo{nullptr};
    QStackedWidget* m_stack{nullptr};
    QTabWidget*     m_tab_widget{nullptr};
    QWidget*        m_tela_inicial{nullptr};
    QToolButton*    m_btn_nova_aba{nullptr};
    QPushButton*    m_btn_configuracoes{nullptr};
    QPushButton*    m_btn_ajuda{nullptr};
    QToolButton*    m_btn_tema{nullptr};
    QToolButton*    m_btn_modo_tcg{nullptr};
    QToolButton*    m_btn_modo_vgc{nullptr};
    int             m_ultimo_idx_tcg{0};  // F35: idx do stack antes de ir para VGC (0=splash, 1=abas)

    // F39 fase 2: status bar com 5 fatias permanentes
    QLabel*  m_status_tema{nullptr};
    QLabel*  m_status_rotacao{nullptr};
    QLabel*  m_status_rede{nullptr};
    QProgressBar* m_status_progresso{nullptr};

    // F39 fase 3 (revisão): QActions compartilhadas entre menu bar e toolbar.
    // Sem abas → sem actions de aba. Toolbar dividida em seções TCG | VGC.
    QAction* m_act_configuracoes{nullptr};
    QAction* m_act_ajuda{nullptr};
    QAction* m_act_busca{nullptr};         // TCG: TelaInicial (Pikachu + busca)
    QAction* m_act_decks{nullptr};         // TCG: AbaDecks (lista)
    QAction* m_act_deckbuilder{nullptr};   // TCG: AbaDeckbuilder (deck atual ou lista)
    QAction* m_act_importar_deck{nullptr}; // TCG: importar PTCGL/Limitless
    QAction* m_act_exportar_deck{nullptr}; // TCG: exportar PTCGL/PDF do deck atual
    QAction* m_act_validar_deck{nullptr};  // TCG: validar deck atual (foca cabeçalho)
    QAction* m_act_vgc_visao{nullptr};   // VGC: visão geral
    QAction* m_act_vgc_regras{nullptr};  // VGC: regras
    QAction* m_act_vgc_equipe{nullptr};  // VGC: construção de equipe
    QAction* m_act_vgc_estrategias{nullptr};
    QAction* m_act_vgc_recursos{nullptr};
    QAction* m_act_tema_cicla{nullptr};
    QAction* m_act_idioma{nullptr};      // F31: seletor rápido de idioma
    // (Mantidos para compatibilidade, mas não conectados a nenhum menu/toolbar)
    QAction* m_act_modo_tcg{nullptr};
    QAction* m_act_modo_vgc{nullptr};
    QPointer<DialogoAjuda> m_dialogo_ajuda;
};

} // namespace apresentacao
