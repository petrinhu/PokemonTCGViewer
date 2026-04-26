#pragma once

#include "dominio/entidades/deck.h"
#include "dominio/interfaces/i_repositorio_decks.h"
#include "dominio/interfaces/i_serializador_ptcgl.h"
#include "dominio/interfaces/i_importador_limitless.h"

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <memory>

namespace apresentacao {

class AbaDecks : public QWidget {
    Q_OBJECT
public:
    explicit AbaDecks(
        std::shared_ptr<dominio::IRepositorioDecks>   repo,
        std::shared_ptr<dominio::ISerializadorPtcgl>  serializador,
        std::shared_ptr<dominio::IImportadorLimitless> importador = nullptr,
        QWidget* parent = nullptr
    );

    // F39: chamável de fora (menu/toolbar TCG > Importar deck)
    void solicitarImportacao() { importarTexto(); }

    // F39: id do deck atualmente destacado na lista (vazio se nenhum).
    // Usado por handlers da JanelaPrincipal para evitar abrir
    // DialogoEscolherDeck quando o usuário já tem uma seleção visível.
    QString deckSelecionado() const;

    // Wrappers públicos para testes unitários (sem diálogos modais bloqueantes)
    void simularNovoDeck();
    void simularDuplicarDeck(const QString& deck_id) { duplicarDeck(deck_id); }
    void simularDeletarDeck(const QString& deck_id)  { deletarDeckSemConfirmacao(deck_id); }
    void simularExportarDeck(const QString& deck_id) { exportarDeckParaClipboard(deck_id); }
    void simularExibicao() { recarregar(); }
    void simularSelecionar(const QString& deck_id);
    void simularClicarBotaoDeletar();
    int  tamanhoLista() const;

signals:
    void abrirDeck(const QString& deck_id);

protected:
    // Recarrega do repo sempre que a aba volta a ser exibida — captura
    // decks criados em outros fluxos (ex.: DialogoEscolherDeck).
    void showEvent(QShowEvent* e) override;

private slots:
    void mostrarMenuContexto(const QPoint& pos);
    void duplicarDeck(const QString& deck_id);
    void deletarDeck(const QString& deck_id);
    void deletarDeckSemConfirmacao(const QString& deck_id);
    void exportarDeck(const QString& deck_id);
    void exportarDeckParaClipboard(const QString& deck_id);

private:
    void recarregar();
    void importarTexto();
    void aoClicarBotaoDeletar();

    std::shared_ptr<dominio::IRepositorioDecks>    m_repo;
    std::shared_ptr<dominio::ISerializadorPtcgl>   m_serializador;
    std::shared_ptr<dominio::IImportadorLimitless> m_importador;
    QListWidget* m_lista{nullptr};
    QPushButton* m_btn_novo{nullptr};
    QPushButton* m_btn_importar{nullptr};
    QPushButton* m_btn_deletar{nullptr};
};

} // namespace apresentacao
