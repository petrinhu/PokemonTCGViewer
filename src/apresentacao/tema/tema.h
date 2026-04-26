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
QString focusHalo();  // cor da borda 2px ao redor de inputs com foco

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

} // namespace tema
