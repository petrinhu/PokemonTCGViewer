#pragma once

#include "dominio/entidades/carta_pokemon.h"

#include <QString>
#include <QStringList>
#include <QByteArray>
#include <optional>

namespace dominio {

class IGerenciadorCache {
public:
    virtual ~IGerenciadorCache() = default;

    virtual bool salvarCarta(const CartaPokemon& carta) = 0;
    virtual std::optional<CartaPokemon> recuperarCarta(const QString& id) const = 0;
    virtual bool salvarImagem(const QString& url, const QByteArray& dados) = 0;
    virtual std::optional<QByteArray> recuperarImagem(const QString& url) const = 0;

    // Lookup por (colecao_ptcgo, numero) — útil quando o id da API
    // (ex.: sv2-191) não é conhecido mas o snapshot do deck guarda
    // colecao_ptcgo + numero. Default: nullopt para implementações que não
    // suportam (fakes de teste podem não precisar sobrescrever).
    virtual std::optional<CartaPokemon> recuperarCartaPorSetNum(
        const QString& /*colecao_ptcgo*/, const QString& /*numero*/) const { return std::nullopt; }

    // Lista de nomes únicos no cache, ordenados ASC. Usado pelo QCompleter
    // de busca simples (F34.1). Default: vazio para fakes/testes que não
    // precisam sobrescrever.
    virtual QStringList listarNomesConhecidos() const { return {}; }
};

} // namespace dominio
