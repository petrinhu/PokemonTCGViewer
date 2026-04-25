#pragma once

#include <QString>

// Paleta Breeze Light / Breeze Dark + fonte Inter + QSS global.
// Light/dark: respeita configuração do SO (Auto) ou forçado via definirModo().
namespace tema {

enum class ModoTema { Auto, Claro, Escuro };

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

// Exposto para testes — retorna o QSS completo aplicado em `aplicar()`.
QString gerarQss();

} // namespace tema
