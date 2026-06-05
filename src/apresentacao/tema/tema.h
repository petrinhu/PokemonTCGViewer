#pragma once

#include <QString>
#include <QColor>
#include <QMetaType>

// Paleta Breeze Light / Breeze Dark + fonte Inter + QSS global.
// Light/dark: respeita configuração do SO (Auto) ou forçado via definirModo().
namespace tema {

enum class ModoTema { Auto, Claro, Escuro };

} // tema (fechar para o macro funcionar)

Q_DECLARE_METATYPE(tema::ModoTema)

namespace tema {

void     aplicar();
void     definirModo(ModoTema modo);
ModoTema modoAtual();

// Token getters — retornam a cor correta para o modo ativo
QString acento();
QString negativo();
QString positivo();
QString fundo();
QString superficie();
QString texto();
QString subTexto();
QString borda();
QString aviso();    // amarelo (validação parcial / não-bloqueante)
QString branco();   // #ffffff — texto sobre fundos coloridos ou escuros fixos
QString hover();      // tom intermediário entre fundo e superficie para :hover
QString alternada();  // alternate-background-color de tabelas
QString focusHalo();  // cor da borda 2px ao redor de inputs/foco (AA, AUD-A11Y-2)
QString acentoTexto();   // acento como TEXTO sobre fundo (AA, AUD-A11Y-3)
QString negativoTexto(); // negativo como TEXTO de erro (AA, AUD-A11Y-3)
QString avisoTexto();    // aviso como TEXTO de validação (AA, AUD-A11Y-3)

// Overloads QColor — para F32.1 (QPropertyAnimation interpola QColor, não QString)
QColor acentoCor();
QColor hoverCor();
QColor superficieCor();
QColor fundoCor();
QColor textoCor();
QColor positivoCor();
QColor negativoCor();

// Exposto para testes — retorna o QSS completo aplicado em `aplicar()`.
QString gerarQss();

// Carrega o template :/temas/breeze.qss.in (qFatal se ausente).
QString carregarTemplate();

// Substitui @TOKEN@ pelos valores correntes dos getters de tema.
QString substituirTokens(const QString& template_qss);

} // namespace tema
