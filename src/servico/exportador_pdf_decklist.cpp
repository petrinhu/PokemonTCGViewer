#include "exportador_pdf_decklist.h"

#include <QDateTime>
#include <QString>

namespace servico {

QString ExportadorPdfDecklist::gerarHtml(
    const dominio::Deck& /*deck*/,
    const dominio::EstadoValidacao& /*validacao*/,
    const QString& /*formato_detectado*/) const
{
    return QStringLiteral("<html></html>");
}

} // namespace servico
