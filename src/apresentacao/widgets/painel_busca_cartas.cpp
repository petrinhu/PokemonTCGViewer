#include "painel_busca_cartas.h"
#include "grid_cartas.h"
#include "apresentacao/animacoes/animacao_hover.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPointer>

namespace apresentacao {

PainelBuscaCartas::PainelBuscaCartas(
    std::shared_ptr<dominio::IServicoConsultaCartas> servico,
    dominio::IClienteHttp& cliente,
    dominio::IGerenciadorCache& cache,
    QWidget* parent)
    : QWidget(parent)
    , m_servico(std::move(servico))
    , m_cliente(cliente)
    , m_cache(cache)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    // Linha superior: campo + botão
    auto* barra = new QHBoxLayout();
    barra->setSpacing(6);

    m_campo = new QLineEdit(this);
    m_campo->setPlaceholderText(tr("Buscar carta por nome..."));
    m_campo->setAccessibleName(tr("Buscar carta por nome"));
    connect(m_campo, &QLineEdit::returnPressed, this, &PainelBuscaCartas::buscar);

    m_btn = new QPushButton(tr("Buscar"), this);
    m_btn->setObjectName("primary");
    apresentacao::animacoes::aplicarHoverAnim(m_btn);
    connect(m_btn, &QPushButton::clicked, this, &PainelBuscaCartas::buscar);

    barra->addWidget(m_campo, 1);
    barra->addWidget(m_btn);
    root->addLayout(barra);

    // Grid de resultados
    m_grid = new GridCartas(m_cliente, m_cache, this);
    root->addWidget(m_grid, 1);

    connect(m_grid, &GridCartas::cartaClicada,
            this, &PainelBuscaCartas::cartaClicada);
}

void PainelBuscaCartas::buscar()
{
    const QString consulta = m_campo->text().trimmed();
    if (consulta.length() < 3) return;

    m_grid->mostrarCarregando();
    m_servico->consultarCartas(consulta,
        [self = QPointer<PainelBuscaCartas>(this)](QVector<dominio::CartaPokemon> cartas, const QString& erro) {
            if (!self) return;
            if (!erro.isEmpty()) {
                self->m_grid->limpar();
                return;
            }
            self->m_grid->exibirCartas(cartas);
        });
}

} // namespace apresentacao
