#pragma once

#include <QMainWindow>
#include <memory>

// Forward declarations — tipos completos só necessários no .cpp
class QStackedWidget;
class QTabWidget;
class QPushButton;
class QToolButton;

namespace dominio        { struct CartaPokemon; }
namespace infraestrutura {
    class GerenciadorBancoDados;
    class GerenciadorCacheCartas;
    class GerenciadorChaves;
    class ClienteHttp;
}
namespace servico        { class ServicoConsultaCartas; class ServicoResultadosCompetitivos; }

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

private:
    void configurarUI();
    void configurarServicos();
    void configurarBarraTitulo();
    QTabWidget* criarWidgetAbas(QStackedWidget* stack);
    void ciclarTema();
    void atualizarBotaoTema();

    // Infraestrutura (owned) — todos como unique_ptr para isolamento de includes
    std::unique_ptr<infraestrutura::GerenciadorBancoDados>   m_banco;
    std::unique_ptr<infraestrutura::GerenciadorCacheCartas>  m_cache;
    std::unique_ptr<infraestrutura::GerenciadorChaves>       m_gerenciador_chaves;
    infraestrutura::ClienteHttp*                             m_cliente_http{nullptr};

    // Serviços (owned via shared_ptr para DIP)
    std::shared_ptr<servico::ServicoConsultaCartas>         m_servico_cartas;
    std::shared_ptr<servico::ServicoResultadosCompetitivos> m_servico_resultados;

    void mostrarTelaInicial();
    void mostrarAbas();
    void abrirAbaPesquisa(const QString& consulta);
    void abrirNovaAbaInicial();

    // UI
    QWidget*        m_barra_titulo{nullptr};
    QStackedWidget* m_stack{nullptr};
    QTabWidget*     m_tab_widget{nullptr};
    QWidget*        m_tela_inicial{nullptr};
    QToolButton*    m_btn_nova_aba{nullptr};
    QPushButton*    m_btn_configuracoes{nullptr};
    QToolButton*    m_btn_tema{nullptr};
};

} // namespace apresentacao
