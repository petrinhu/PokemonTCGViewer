#include "modelo_ajuda.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QtDebug>

#include <algorithm>

namespace {
// F31: lookup helper. Tradução vai pelo contexto "help" — alimentado
// por src/apresentacao/widgets/help_strings_gerado.cpp (gerado pelo
// script tools/i18n/help_to_strings.py a partir do conteudo.master.json).
inline QString trHelp(const QString& texto_pt_br)
{
    if (texto_pt_br.isEmpty()) return texto_pt_br;
    return QCoreApplication::translate("help", texto_pt_br.toUtf8().constData());
}
}  // namespace

namespace apresentacao {

namespace {

QString htmlPlaceholderPadrao()
{
    return QStringLiteral(
        "<h2>Em desenvolvimento</h2>"
        "<p>Esta área cobrirá <b>Pokémon VGC</b> em versões futuras do app. "
        "Acompanhe o changelog para saber quando ficar disponível.</p>");
}

QString htmlFallbackInfantil()
{
    return QStringLiteral(
        "<h2>Conteúdo só no Modo Adulto</h2>"
        "<p>Este tópico tem apenas a versão completa (Modo Adulto). "
        "Troque o modo no topo da janela para ler.</p>");
}

}  // namespace

ModeloAjuda::ModeloAjuda()
{
    m_idioma = QStringLiteral("master");  // metadado: master.json é a fonte
    const QString caminho = QStringLiteral(":/help/conteudo.master.json");
    QFile arq(caminho);
    if (!arq.open(QIODevice::ReadOnly)) {
        m_ok = false;
        m_erro = QStringLiteral("Arquivo de ajuda não encontrado: %1").arg(caminho);
        return;
    }
    parsear(arq.readAll());
}

ModeloAjuda ModeloAjuda::comJsonInline(const QByteArray& json, QString idioma)
{
    ModeloAjuda m;
    m.m_idioma = std::move(idioma);
    m.parsear(json);
    return m;
}

void ModeloAjuda::parsear(const QByteArray& bytes)
{
    QJsonParseError err{};
    const auto doc = QJsonDocument::fromJson(bytes, &err);
    if (err.error != QJsonParseError::NoError) {
        m_ok = false;
        m_erro = QStringLiteral("JSON inválido (offset %1): %2")
                     .arg(err.offset)
                     .arg(err.errorString());
        return;
    }
    if (!doc.isObject()) {
        m_ok = false;
        m_erro = QStringLiteral("JSON raiz não é objeto");
        return;
    }
    const auto raiz = doc.object();
    const auto arr_nos = raiz.value(QStringLiteral("nos")).toArray();
    QSet<QString> ids_vistos;
    for (const auto v_no : arr_nos) {
        const auto obj = v_no.toObject();
        NoAjuda no;
        no.id = obj.value(QStringLiteral("id")).toString();
        // F31: titulo, infantil, adulto passam por trHelp() — locale
        // efetivo definido pelo QTranslator instalado em main.cpp.
        no.titulo = trHelp(obj.value(QStringLiteral("titulo")).toString());
        no.icone = obj.value(QStringLiteral("icone")).toString();
        no.pai = obj.value(QStringLiteral("pai")).toString();
        no.adulto_only = obj.value(QStringLiteral("adulto_only")).toBool(false);
        no.placeholder = obj.value(QStringLiteral("placeholder")).toBool(false);
        if (no.id.isEmpty() || no.titulo.isEmpty()) {
            qWarning() << "F30: nó descartado por id/titulo vazio:" << obj;
            continue;
        }
        if (ids_vistos.contains(no.id)) {
            qWarning() << "F30: id duplicado descartado:" << no.id;
            continue;
        }
        ids_vistos.insert(no.id);
        m_nos.push_back(no);
        m_html.insert(no.id,
                      {trHelp(obj.value(QStringLiteral("infantil")).toString()),
                       trHelp(obj.value(QStringLiteral("adulto")).toString())});
    }
    // Descarta nós cujo pai não existe (segunda passada).
    QSet<QString> ids_validos;
    for (const auto& n : m_nos) ids_validos.insert(n.id);
    m_nos.erase(std::remove_if(m_nos.begin(), m_nos.end(),
                               [&](const NoAjuda& n) {
                                   if (!n.pai.isEmpty() && !ids_validos.contains(n.pai)) {
                                       qWarning() << "F30: pai inexistente, nó descartado:" << n.id
                                                  << "->" << n.pai;
                                       return true;
                                   }
                                   return false;
                               }),
                m_nos.end());
    m_ok = true;
}

std::optional<QString> ModeloAjuda::htmlPara(const QString& id, ModoAjuda modo) const
{
    const NoAjuda* no = nullptr;
    for (const auto& n : m_nos) {
        if (n.id == id) { no = &n; break; }
    }
    if (!no) return std::nullopt;
    if (no->placeholder) return htmlPlaceholderPadrao();
    const auto it = m_html.find(id);
    if (it == m_html.end()) return std::nullopt;
    const QString& html = (modo == ModoAjuda::Infantil) ? it->first : it->second;
    if (html.isEmpty() && modo == ModoAjuda::Infantil) {
        return htmlFallbackInfantil();
    }
    return html;
}

}  // namespace apresentacao
