#pragma once

#include <QString>
#include <QStringList>

// F37: cálculo da janela Standard atual de marcas de regulação.
// Pokémon TCG usa letras A–Z impressas nas cartas para indicar geração.
// O Standard vigente cobre a marca mais recente + N anteriores (default 2).
//
// Função pura — sem dependência de QSettings, testável headless.
namespace dominio::regulacao {

// Calcula a janela Standard ordenada cronologicamente (mais antiga → mais recente).
// Ex.: calcularJanela('J', 2) → ["H", "I", "J"].
//
// Validações:
// - `atual` deve ser letra A–Z (maiúscula). Caso contrário retorna lista vazia.
// - `anteriores` < 0 retorna lista vazia.
// - `anteriores` é truncado para não passar antes de 'A' (evita letras inválidas).
QStringList calcularJanela(QChar atual, int anteriores);

// Versão de conveniência: aceita string (pega 1ª letra), faz uppercase.
QStringList calcularJanela(const QString& atual, int anteriores);

// F34.2 — Lista oficial de marcas válidas no formato Expandido.
// Atualmente cobre D–J (era Sword&Shield em diante). Expansão futura
// (ex.: K) é adicionada aqui sem mexer no resto do código.
QStringList marcasExpandidas();

}  // namespace dominio::regulacao
