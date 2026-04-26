#pragma once

#include "dominio/entidades/carta_pokemon.h"
#include "dominio/interfaces/i_gerenciador_cache.h"

#include <QString>
#include <QByteArray>
#include <QSqlDatabase>
#include <optional>

namespace infraestrutura {

// TTL padrão de cache: 24 horas para metadados, 7 dias para imagens
static constexpr qint64 TTL_METADADOS_SEG = 86400;
static constexpr qint64 TTL_IMAGENS_SEG   = 604800;

class GerenciadorCacheCartas : public dominio::IGerenciadorCache {
public:
    explicit GerenciadorCacheCartas(QSqlDatabase& banco);

    // Metadados de carta
    bool salvarCarta(const dominio::CartaPokemon& carta) override;
    std::optional<dominio::CartaPokemon> recuperarCarta(const QString& id) const override;
    std::optional<dominio::CartaPokemon> recuperarCartaPorSetNum(
        const QString& colecao_ptcgo, const QString& numero) const override;

    // Imagens
    bool salvarImagem(const QString& url, const QByteArray& dados) override;
    std::optional<QByteArray> recuperarImagem(const QString& url) const override;

    // Autocomplete (F34.1) — distintos ordenados ASC.
    QStringList listarNomesConhecidos() const override;

private:
    QSqlDatabase& m_banco;

    static dominio::CartaPokemon cartaDeJson(const QString& json);
    static QString cartaParaJson(const dominio::CartaPokemon& carta);
    static bool expirado(qint64 timestamp, qint64 ttl_seg);
};

} // namespace infraestrutura
