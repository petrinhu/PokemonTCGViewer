#include "servico/exportador_pdf_decklist.h"
#include "dominio/entidades/deck.h"
#include "dominio/entidades/estado_validacao_deck.h"

#include <QObject>
#include <QTest>

namespace {
[[maybe_unused]]
dominio::DeckItem mk(const QString& id, const QString& nome, int qtd,
                    const QString& super, const QString& sub_trainer = "",
                    bool basica = false, bool ace = false) {
    dominio::DeckItem i;
    i.carta_id_api = id; i.nome = nome; i.set_ptcgo = "PAL"; i.numero = "1";
    i.supertipo = super; i.quantidade = qtd;
    i.subtipo_trainer = sub_trainer; i.subtipo_basic = basica; i.subtipo_ace_spec = ace;
    return i;
}
} // anon

class TestExportadorPdfDecklist : public QObject {
    Q_OBJECT
private slots:
    void deckVazio_geraHtmlSemSections();
    void agrupamento_respeitaOrdemFixa();
    void ordenacaoDentroDeSection_qtdDescNomeAsc();
    void aceSpec_recebeBadgeNoNome();
    void cabecalho_contemNomeJogadorFormatoTotal();
    void escapeDeHtmlEspecial_evitaInjection();
    void trainerSemSubtipo_caiEmTrainerOutro();
};

void TestExportadorPdfDecklist::deckVazio_geraHtmlSemSections()    { QFAIL("stub"); }
void TestExportadorPdfDecklist::agrupamento_respeitaOrdemFixa()    { QFAIL("stub"); }
void TestExportadorPdfDecklist::ordenacaoDentroDeSection_qtdDescNomeAsc() { QFAIL("stub"); }
void TestExportadorPdfDecklist::aceSpec_recebeBadgeNoNome()        { QFAIL("stub"); }
void TestExportadorPdfDecklist::cabecalho_contemNomeJogadorFormatoTotal() { QFAIL("stub"); }
void TestExportadorPdfDecklist::escapeDeHtmlEspecial_evitaInjection()     { QFAIL("stub"); }
void TestExportadorPdfDecklist::trainerSemSubtipo_caiEmTrainerOutro()     { QFAIL("stub"); }

#include "test_exportador_pdf_decklist.moc"

QTEST_APPLESS_MAIN(TestExportadorPdfDecklist)
