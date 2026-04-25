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

void TestExportadorPdfDecklist::deckVazio_geraHtmlSemSections() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "Vazio"; d.tamanho_alvo = 60;
    dominio::EstadoValidacao v; v.total = 0; v.completo = false; v.valido = false;

    const QString html = e.gerarHtml(d, v, "Indeterminado");

    QVERIFY(html.contains(QStringLiteral("Vazio")));
    QVERIFY(html.contains(QStringLiteral("Total: 0/60")));
    QVERIFY(!html.contains(QStringLiteral("Pokémon (")));
    QVERIFY(!html.contains(QStringLiteral("Energy (")));
}
void TestExportadorPdfDecklist::agrupamento_respeitaOrdemFixa() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("e1","Basic Fire Energy",13,"Energy","",true)
            << mk("p1","Charizard ex",4,"Pokémon")
            << mk("t1","Iono",4,"Trainer","Supporter")
            << mk("t2","Ultra Ball",4,"Trainer","Item")
            << mk("t3","Path to the Peak",2,"Trainer","Stadium")
            << mk("t4","Forest Seal Stone",1,"Trainer","Tool");
    dominio::EstadoValidacao v; v.total = 28; v.completo = false; v.valido = true;

    const QString h = e.gerarHtml(d, v, "Standard");

    const int iPok = h.indexOf("Pokémon (");
    const int iSup = h.indexOf("Supporter (");
    const int iIte = h.indexOf("Item (");
    const int iSta = h.indexOf("Stadium (");
    const int iToo = h.indexOf("Tool (");
    const int iEne = h.indexOf("Energy (");

    QVERIFY(iPok > 0); QVERIFY(iSup > iPok); QVERIFY(iIte > iSup);
    QVERIFY(iSta > iIte); QVERIFY(iToo > iSta); QVERIFY(iEne > iToo);
}

void TestExportadorPdfDecklist::ordenacaoDentroDeSection_qtdDescNomeAsc() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("p1","Charmander",2,"Pokémon")
            << mk("p2","Charizard ex",4,"Pokémon")
            << mk("p3","Pidgey",2,"Pokémon")
            << mk("p4","Pidgeot ex",1,"Pokémon");
    dominio::EstadoValidacao v; v.total = 9;

    const QString h = e.gerarHtml(d, v, "Standard");

    const int i4  = h.indexOf("Charizard ex");
    const int iCm = h.indexOf("Charmander");
    const int iPg = h.indexOf("Pidgey");
    const int iPe = h.indexOf("Pidgeot ex");

    QVERIFY(i4 < iCm);   // qtd 4 vem antes
    QVERIFY(iCm < iPg);  // qtd 2: Charmander antes de Pidgey (asc)
    QVERIFY(iPg < iPe);  // qtd 2 antes de qtd 1
}
void TestExportadorPdfDecklist::aceSpec_recebeBadgeNoNome() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("t1","Lost City",1,"Trainer","Stadium",false,/*ace=*/true);
    dominio::EstadoValidacao v; v.total = 1;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Lost City")));
    QVERIFY(h.contains(QStringLiteral("ACE SPEC")));
}
void TestExportadorPdfDecklist::cabecalho_contemNomeJogadorFormatoTotal() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "Charizard Box"; d.tamanho_alvo = 60;
    d.jogador = "Ash Ketchum";
    d.itens << mk("p1","Charizard ex",4,"Pokémon");
    dominio::EstadoValidacao v; v.total = 4;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Charizard Box")));
    QVERIFY(h.contains(QStringLiteral("Ash Ketchum")));
    QVERIFY(h.contains(QStringLiteral("Standard")));
    QVERIFY(h.contains(QStringLiteral("Total: 4/60")));
}
void TestExportadorPdfDecklist::escapeDeHtmlEspecial_evitaInjection() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "<script>&alert"; d.tamanho_alvo = 60;
    d.jogador = "\"x\"";
    dominio::EstadoValidacao v; v.total = 0;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(!h.contains(QStringLiteral("<script>")));
    QVERIFY( h.contains(QStringLiteral("&lt;script&gt;")));
    QVERIFY( h.contains(QStringLiteral("&amp;alert")));
    QVERIFY( h.contains(QStringLiteral("&quot;x&quot;")));
}
void TestExportadorPdfDecklist::trainerSemSubtipo_caiEmTrainerOutro() {
    servico::ExportadorPdfDecklist e;
    dominio::Deck d; d.id = "d"; d.nome = "T"; d.tamanho_alvo = 60;
    d.itens << mk("t1","Trainer Velho",2,"Trainer",""); // sem subtipo_trainer
    dominio::EstadoValidacao v; v.total = 2;

    const QString h = e.gerarHtml(d, v, "Standard");
    QVERIFY(h.contains(QStringLiteral("Trainer (outro)")));
    QVERIFY(h.contains(QStringLiteral("Trainer Velho")));
}

#include "test_exportador_pdf_decklist.moc"

QTEST_APPLESS_MAIN(TestExportadorPdfDecklist)
