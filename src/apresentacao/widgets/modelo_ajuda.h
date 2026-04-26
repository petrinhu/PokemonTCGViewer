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
    // Construção a partir do QResource (uso em produção).
    explicit ModeloAjuda(QString idioma = QStringLiteral("pt-br"));

    // Construção a partir de bytes JSON inline (uso em testes).
    static ModeloAjuda comJsonInline(const QByteArray& json,
                                     QString idioma = QStringLiteral("pt-br"));

    [[nodiscard]] const QVector<NoAjuda>& arvore() const { return m_nos; }
    [[nodiscard]] std::optional<QString> htmlPara(const QString& id, ModoAjuda modo) const;
    [[nodiscard]] bool carregadoOk() const { return m_ok; }
    [[nodiscard]] QString erro() const { return m_erro; }
    [[nodiscard]] QString idioma() const { return m_idioma; }

private:
    ModeloAjuda() = default;
    void parsear(const QByteArray& bytes);

    QString m_idioma;
    QVector<NoAjuda> m_nos;
    QHash<QString, QPair<QString, QString>> m_html;  // id -> (infantil_html, adulto_html)
    bool m_ok{false};
    QString m_erro;
};

}  // namespace apresentacao
