#pragma once

#include <QHash>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>

namespace apresentacao {

enum class ModoAjuda { Infantil, Adulto };

struct NoAjuda {
    QString id;
    QString titulo;
    QString icone;            // emoji ou "" para sem ícone
    QString pai;              // id do nó pai, "" para raiz
    bool adulto_only{false};
    bool placeholder{false};
};

class ModeloAjuda {
public:
    // F31: construção a partir de :/help/conteudo.master.json. Os
    // textos (titulo/infantil/adulto) passam por
    // QCoreApplication::translate("help", ...) em runtime — locale
    // efetivo é definido pelo QTranslator instalado em main.cpp.
    explicit ModeloAjuda();

    // Construção a partir de bytes JSON inline (uso em testes).
    // O parâmetro idioma é só metadado; tradução continua usando
    // o QTranslator global. Tests sem translator instalado verão
    // strings pt-br (fallback Qt nativo).
    static ModeloAjuda comJsonInline(const QByteArray& json,
                                     QString idioma = QStringLiteral("pt-br"));

    [[nodiscard]] const QVector<NoAjuda>& arvore() const { return m_nos; }
    [[nodiscard]] std::optional<QString> htmlPara(const QString& id, ModoAjuda modo) const;
    [[nodiscard]] bool carregadoOk() const { return m_ok; }
    [[nodiscard]] QString erro() const { return m_erro; }
    [[nodiscard]] QString idioma() const { return m_idioma; }

private:
    void parsear(const QByteArray& bytes);

    QString m_idioma;
    QVector<NoAjuda> m_nos;
    QHash<QString, QPair<QString, QString>> m_html;  // id -> (infantil_html, adulto_html)
    bool m_ok{false};
    QString m_erro;
};

}  // namespace apresentacao
