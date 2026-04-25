#pragma once

#include "dominio/interfaces/i_importador_limitless.h"
#include "dominio/interfaces/i_cliente_http.h"
#include "dominio/interfaces/i_repositorio_cartas.h"

namespace infraestrutura {

class ImportadorLimitlessHttp : public dominio::IImportadorLimitless {
public:
    ImportadorLimitlessHttp(dominio::IClienteHttp& cliente,
                             dominio::IRepositorioCartas& repo_cartas);

    void importar(const QString& url_ou_id,
                  std::function<void(dominio::ResultadoParsePtcgl)> callback) override;

private:
    dominio::IClienteHttp&       m_cliente;
    dominio::IRepositorioCartas& m_repo_cartas;
};

} // namespace infraestrutura
