#pragma once

#include "dominio/interfaces/i_exportador_pdf_decklist.h"

namespace servico {

class ExportadorPdfDecklist : public dominio::IExportadorPdfDecklist {
public:
    QString gerarHtml(const dominio::Deck& deck,
                      const dominio::EstadoValidacao& validacao,
                      const QString& formato_detectado) const override;
};

} // namespace servico
