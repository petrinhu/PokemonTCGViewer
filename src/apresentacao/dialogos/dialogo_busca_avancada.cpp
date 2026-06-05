#include "dialogo_busca_avancada.h"

#include "apresentacao/rotacao/notificador.h"
#include "dominio/regulacao.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

namespace apresentacao {

namespace {

QPushButton* criarChipSubtipo(QWidget* parent, const QString& objName,
                              const QString& texto)
{
    auto* b = new QPushButton(texto, parent);
    b->setObjectName(objName);
    b->setProperty("class", "chip");
    b->setCheckable(true);
    b->setEnabled(false);
    b->setMinimumSize(36, 28);  // A11Y-8: alvo de toque/foco >= 24px
    b->setToolTip(QObject::tr("Subtipo %1").arg(texto));          // A11Y-6
    b->setAccessibleName(QObject::tr("Subtipo %1").arg(texto));   // A11Y-6
    return b;
}

QPushButton* criarChipLetra(QWidget* parent, const QString& letra)
{
    auto* b = new QPushButton(letra, parent);
    b->setObjectName(QStringLiteral("rot_letra_%1").arg(letra));
    b->setProperty("class", "chip");
    b->setCheckable(true);
    b->setEnabled(false);
    b->setMinimumSize(40, 32);
    b->setToolTip(QObject::tr("Marca de regulação %1").arg(letra));         // A11Y-6
    b->setAccessibleName(QObject::tr("Marca de regulação %1").arg(letra));  // A11Y-6
    return b;
}

// F34.2 — labels e ícones dos tipos elementais.
// Map en (API) → pt-br (UI) + ícone embutido em qrc.
struct TipoElemental {
    QString api_value;   // valor enviado para pokemontcg.io
    QString label_ptbr;  // exibido na UI (com tr())
    QString icon_alias;  // qrc:/<alias>
};

QList<TipoElemental> tiposElementais()
{
    return {
        {"Grass",     QObject::tr("Planta"),    ":/tipos/Grass.png"},
        {"Fire",      QObject::tr("Fogo"),      ":/tipos/Fire.png"},
        {"Water",     QObject::tr("Água"),      ":/tipos/Water.png"},
        {"Lightning", QObject::tr("Elétrico"),  ":/tipos/Lightning.png"},
        {"Psychic",   QObject::tr("Psíquico"),  ":/tipos/Psychic.png"},
        {"Fighting",  QObject::tr("Lutador"),   ":/tipos/Fighting.png"},
        {"Darkness",  QObject::tr("Sombrio"),   ":/tipos/Darkness.png"},
        {"Metal",     QObject::tr("Metálico"),  ":/tipos/Metal.png"},
        {"Fairy",     QObject::tr("Fada"),      ":/tipos/Fairy.png"},
        {"Dragon",    QObject::tr("Dragão"),    ":/tipos/Dragon.png"},
        {"Colorless", QObject::tr("Incolor"),   ":/tipos/Colorless.png"},
    };
}

} // anon

DialogoBuscaAvancada::DialogoBuscaAvancada(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Busca avançada"));
    setModal(false);
    resize(640, 760);

    auto* root   = new QVBoxLayout(this);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* container = new QWidget(scroll);
    auto* form      = new QVBoxLayout(container);

    // ---------------- Bloco 2.1 — Tipo de carta ----------------
    auto* gb_tipo  = new QGroupBox(tr("Tipo de carta"), container);
    auto* lay_tipo = new QHBoxLayout(gb_tipo);
    m_chk_pokemon   = new QCheckBox("Pokémon", gb_tipo);
    m_chk_treinador = new QCheckBox(tr("Treinador"), gb_tipo);
    m_chk_energia   = new QCheckBox(tr("Energia"), gb_tipo);
    lay_tipo->addWidget(m_chk_pokemon);
    lay_tipo->addWidget(m_chk_treinador);
    lay_tipo->addWidget(m_chk_energia);
    lay_tipo->addStretch();
    form->addWidget(gb_tipo);

    // ---------------- Bloco 2.2 — Subtipos ----------------
    auto* gb_sub  = new QGroupBox(tr("Subtipo"), container);
    auto* lay_sub = new QVBoxLayout(gb_sub);

    // Header — operador lógico (OU/E) entre os chips marcados.
    auto* lay_op = new QHBoxLayout();
    auto* lbl_op = new QLabel(tr("Combinar com:"), gb_sub);
    m_op_subtipos_ou = new QRadioButton(tr("OU (qualquer)"),  gb_sub);
    m_op_subtipos_e  = new QRadioButton(tr("E (todos)"),       gb_sub);
    m_op_subtipos_ou->setObjectName("op_subtipos_ou");
    m_op_subtipos_e ->setObjectName("op_subtipos_e");
    m_op_subtipos_ou->setToolTip(tr("Card passa se MATCHA QUALQUER um dos chips marcados — busca ampla"));
    m_op_subtipos_e ->setToolTip(tr("Card precisa MATCHAR TODOS os chips marcados — busca restritiva"));
    m_op_subtipos_ou->setChecked(true);
    auto* op_grupo = new QButtonGroup(this);
    op_grupo->addButton(m_op_subtipos_ou);
    op_grupo->addButton(m_op_subtipos_e);
    lay_op->addWidget(lbl_op);
    lay_op->addWidget(m_op_subtipos_ou);
    lay_op->addWidget(m_op_subtipos_e);
    lay_op->addStretch();
    lay_sub->addLayout(lay_op);

    auto* linha_pkm = new QHBoxLayout();
    m_chip_subtipo_ex     = criarChipSubtipo(gb_sub, "subtipo_ex",     "EX");
    m_chip_subtipo_mega   = criarChipSubtipo(gb_sub, "subtipo_mega",   "Mega");
    m_chip_subtipo_gx     = criarChipSubtipo(gb_sub, "subtipo_gx",     "GX");
    m_chip_subtipo_v      = criarChipSubtipo(gb_sub, "subtipo_v",      "V");
    m_chip_subtipo_vmax   = criarChipSubtipo(gb_sub, "subtipo_vmax",   "VMAX");
    m_chip_subtipo_vstar  = criarChipSubtipo(gb_sub, "subtipo_vstar",  "VSTAR");
    m_chip_subtipo_single = criarChipSubtipo(gb_sub, "subtipo_single", "Single Prize");
    for (auto* c : {m_chip_subtipo_ex, m_chip_subtipo_mega, m_chip_subtipo_gx,
                    m_chip_subtipo_v, m_chip_subtipo_vmax, m_chip_subtipo_vstar,
                    m_chip_subtipo_single}) linha_pkm->addWidget(c);
    linha_pkm->addStretch();

    auto* linha_trn = new QHBoxLayout();
    m_chip_trainer_item        = criarChipSubtipo(gb_sub, "trainer_item",        tr("Item"));
    m_chip_trainer_apoiador    = criarChipSubtipo(gb_sub, "trainer_apoiador",    tr("Apoiador"));
    m_chip_trainer_estadio     = criarChipSubtipo(gb_sub, "trainer_estadio",     tr("Estádio"));
    m_chip_trainer_equipamento = criarChipSubtipo(gb_sub, "trainer_equipamento", tr("Equipamento"));
    m_chip_trainer_acespec     = criarChipSubtipo(gb_sub, "trainer_acespec",     "ACE SPEC");
    for (auto* c : {m_chip_trainer_item, m_chip_trainer_apoiador,
                    m_chip_trainer_estadio, m_chip_trainer_equipamento,
                    m_chip_trainer_acespec}) linha_trn->addWidget(c);
    linha_trn->addStretch();

    auto* linha_eng = new QHBoxLayout();
    m_chip_energia_basic   = criarChipSubtipo(gb_sub, "energia_basic",   tr("Básica"));
    m_chip_energia_special = criarChipSubtipo(gb_sub, "energia_special", tr("Especial"));
    linha_eng->addWidget(m_chip_energia_basic);
    linha_eng->addWidget(m_chip_energia_special);
    linha_eng->addStretch();

    lay_sub->addLayout(linha_pkm);
    lay_sub->addLayout(linha_trn);
    lay_sub->addLayout(linha_eng);
    form->addWidget(gb_sub);

    // ---------------- Bloco 2.3 — Tipos elementais ----------------
    auto* gb_elem  = new QGroupBox(tr("Tipo elemental do Pokémon"), container);
    // Grid 6×2 para 11 tipos — não esmaga em janela estreita.
    auto* lay_elem = new QGridLayout(gb_elem);
    lay_elem->setSpacing(4);
    int linha_e = 0, col_e = 0;
    for (const auto& t : tiposElementais()) {
        auto* b = new QPushButton(t.label_ptbr, gb_elem);
        b->setObjectName(QStringLiteral("tipo_%1").arg(t.api_value.toLower()));
        b->setProperty("class", "chip");
        b->setProperty("api_value", t.api_value);  // recuperado em criteriosAtuais
        b->setIcon(QIcon(t.icon_alias));
        b->setIconSize(QSize(18, 18));
        b->setCheckable(true);
        b->setEnabled(false);
        b->setMinimumHeight(32);
        m_chips_elementais << b;
        lay_elem->addWidget(b, linha_e, col_e);
        if (++col_e == 6) { col_e = 0; ++linha_e; }
    }
    form->addWidget(gb_elem);

    // ---------------- Bloco 2.4 — Rotação ----------------
    auto* gb_rot  = new QGroupBox(tr("Rotação"), container);
    auto* lay_rot = new QVBoxLayout(gb_rot);
    auto* rot_radios = new QHBoxLayout();
    m_rot_standard      = new QRadioButton(tr("Standard atual"), gb_rot);
    m_rot_expandido     = new QRadioButton(tr("Expandido"),       gb_rot);
    m_rot_semlimites    = new QRadioButton(tr("Sem limites"),     gb_rot);
    m_rot_personalizado = new QRadioButton(tr("Personalizado"),   gb_rot);
    m_rot_standard->setObjectName("rot_standard");
    m_rot_expandido->setObjectName("rot_expandido");
    m_rot_semlimites->setObjectName("rot_semlimites");
    m_rot_personalizado->setObjectName("rot_personalizado");
    m_rot_standard->setChecked(true);
    auto* rot_grupo = new QButtonGroup(this);
    rot_grupo->addButton(m_rot_standard);
    rot_grupo->addButton(m_rot_expandido);
    rot_grupo->addButton(m_rot_semlimites);
    rot_grupo->addButton(m_rot_personalizado);
    rot_radios->addWidget(m_rot_standard);
    rot_radios->addWidget(m_rot_expandido);
    rot_radios->addWidget(m_rot_semlimites);
    rot_radios->addWidget(m_rot_personalizado);
    rot_radios->addStretch();
    lay_rot->addLayout(rot_radios);

    m_lbl_janela_standard = new QLabel(gb_rot);
    m_lbl_janela_standard->setObjectName("rot_janela_label");
    const auto janela_inicial = apresentacao::rotacao::janelaAtualDoSettings();
    m_lbl_janela_standard->setText(
        tr("Janela atual: ") + janela_inicial.join(", "));
    lay_rot->addWidget(m_lbl_janela_standard);

    // Container das letras A-Z — só visível em Personalizado.
    auto* container_letras = new QWidget(gb_rot);
    container_letras->setObjectName("rot_container_letras");
    container_letras->setVisible(false);
    auto* lay_letras = new QGridLayout(container_letras);
    lay_letras->setSpacing(4);
    lay_letras->setContentsMargins(0, 4, 0, 0);
    int idx = 0;
    for (char ch = 'A'; ch <= 'Z'; ++ch) {
        auto* chip = criarChipLetra(container_letras, QString(QChar(ch)));
        chip->setEnabled(true);  // sempre habilitado quando container visível
        m_chips_letras << chip;
        // Grid 13×2 — 13 chips por linha
        lay_letras->addWidget(chip, idx / 13, idx % 13);
        ++idx;
    }
    lay_rot->addWidget(container_letras);
    m_container_letras = container_letras;
    form->addWidget(gb_rot);

    // ---------------- Bloco 2.5 — HP ----------------
    auto* gb_hp  = new QGroupBox(tr("Filtro de HP"), container);
    auto* lay_hp = new QHBoxLayout(gb_hp);
    m_combo_hp_operador = new QComboBox(gb_hp);
    m_combo_hp_operador->setObjectName("hp_operador");
    m_combo_hp_operador->addItem(tr("Maior ou igual"));
    m_combo_hp_operador->addItem(tr("Menor ou igual"));
    m_combo_hp_operador->addItem(tr("Exatamente igual"));
    m_spin_hp_valor = new QSpinBox(gb_hp);
    m_spin_hp_valor->setObjectName("hp_valor");
    m_spin_hp_valor->setRange(0, 360);
    m_spin_hp_valor->setSingleStep(10);
    m_spin_hp_valor->setSpecialValueText(tr("(qualquer)"));
    lay_hp->addWidget(m_combo_hp_operador);
    lay_hp->addWidget(m_spin_hp_valor);
    lay_hp->addStretch();
    form->addWidget(gb_hp);

    // ---------------- Bloco 2.6 — Set / Raridade / Habilidade ----------------
    auto* gb_outros  = new QGroupBox(tr("Outros filtros"), container);
    auto* lay_outros = new QVBoxLayout(gb_outros);

    auto* lay_set = new QHBoxLayout();
    auto* lbl_set = new QLabel(tr("Coleção:"), gb_outros);
    m_combo_set = new QComboBox(gb_outros);
    m_combo_set->setObjectName("filtro_set");
    m_combo_set->addItem(tr("(qualquer)"), QString());
    lay_set->addWidget(lbl_set);
    lay_set->addWidget(m_combo_set, 1);
    lay_outros->addLayout(lay_set);

    auto* lbl_rar = new QLabel(tr("Raridade:"), gb_outros);
    m_lista_raridades = new QListWidget(gb_outros);
    m_lista_raridades->setObjectName("filtro_raridades");
    m_lista_raridades->setSelectionMode(QAbstractItemView::MultiSelection);
    m_lista_raridades->setMaximumHeight(96);
    for (const auto& r : QStringList{"Common", "Uncommon", "Rare", "Rare Holo",
                                      "Rare Holo EX", "Rare Holo GX",
                                      "Rare Holo V", "Rare Holo VMAX",
                                      "Rare Ultra", "Rare Secret"}) {
        m_lista_raridades->addItem(r);
    }
    lay_outros->addWidget(lbl_rar);
    lay_outros->addWidget(m_lista_raridades);

    auto* lbl_hab = new QLabel(tr("Tem habilidade:"), gb_outros);
    auto* lay_hab = new QHBoxLayout();
    m_hab_qualquer = new QRadioButton(tr("Qualquer"), gb_outros);
    m_hab_tem      = new QRadioButton(tr("Tem"),      gb_outros);
    m_hab_naotem   = new QRadioButton(tr("Não tem"),  gb_outros);
    m_hab_qualquer->setObjectName("hab_qualquer");
    m_hab_tem->setObjectName("hab_tem");
    m_hab_naotem->setObjectName("hab_naotem");
    m_hab_qualquer->setChecked(true);
    auto* hab_grupo = new QButtonGroup(this);
    hab_grupo->addButton(m_hab_qualquer);
    hab_grupo->addButton(m_hab_tem);
    hab_grupo->addButton(m_hab_naotem);
    lay_hab->addWidget(m_hab_qualquer);
    lay_hab->addWidget(m_hab_tem);
    lay_hab->addWidget(m_hab_naotem);
    lay_hab->addStretch();
    lay_outros->addWidget(lbl_hab);
    lay_outros->addLayout(lay_hab);

    form->addWidget(gb_outros);
    form->addStretch();

    scroll->setWidget(container);
    root->addWidget(scroll);

    // ---------------- Rodapé ----------------
    auto* rodape = new QHBoxLayout();
    auto* btn_limpar   = new QPushButton(tr("Limpar tudo"), this);
    auto* btn_cancelar = new QPushButton(tr("Cancelar"),    this);
    auto* btn_aplicar  = new QPushButton(tr("Aplicar"),     this);
    btn_aplicar->setObjectName("primary");
    // F42 D1: Enter dispara Aplicar (ação afirmativa); Esc → Cancelar
    // (QDialog já chama reject() automaticamente via Esc, mas o autoDefault
    // do botão garante que Enter dispare especificamente o Aplicar).
    btn_aplicar->setDefault(true);
    btn_aplicar->setAutoDefault(true);
    btn_cancelar->setAutoDefault(false);
    btn_limpar->setAutoDefault(false);
    // F42 D2: Ctrl+L para limpar todos os filtros do dialog.
    btn_limpar->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    btn_limpar->setToolTip(tr("Limpar todos os filtros — Ctrl+L"));
    rodape->addWidget(btn_limpar);
    rodape->addStretch();
    rodape->addWidget(btn_cancelar);
    rodape->addWidget(btn_aplicar);
    root->addLayout(rodape);

    // ---------------- Conexões ----------------
    connect(m_chk_pokemon,   &QCheckBox::toggled,
            this, &DialogoBuscaAvancada::atualizarDependenciasTipo);
    connect(m_chk_treinador, &QCheckBox::toggled,
            this, &DialogoBuscaAvancada::atualizarDependenciasTipo);
    connect(m_chk_energia,   &QCheckBox::toggled,
            this, &DialogoBuscaAvancada::atualizarDependenciasTipo);
    connect(m_rot_personalizado, &QRadioButton::toggled, this, [this](bool on) {
        m_container_letras->setVisible(on);
        if (!on) for (auto* chip : m_chips_letras) chip->setChecked(false);
    });

    connect(btn_limpar,   &QPushButton::clicked, this, &DialogoBuscaAvancada::onLimpar);
    connect(btn_cancelar, &QPushButton::clicked, this, &DialogoBuscaAvancada::reject);
    connect(btn_aplicar,  &QPushButton::clicked, this, &DialogoBuscaAvancada::onAplicar);

    // F37: atualiza label dinamicamente se rotação mudar com dialog aberto.
    connect(&apresentacao::rotacao::Notificador::instancia(),
            &apresentacao::rotacao::Notificador::janelaMudou,
            this, [this](const QStringList& janela) {
        m_lbl_janela_standard->setText(tr("Janela atual: ") + janela.join(", "));
    });

    atualizarDependenciasTipo();
}

void DialogoBuscaAvancada::atualizarDependenciasTipo()
{
    const bool p = m_chk_pokemon  ->isChecked();
    const bool t = m_chk_treinador->isChecked();
    const bool e = m_chk_energia  ->isChecked();

    auto liga = [](QPushButton* b, bool on) {
        b->setEnabled(on);
        if (!on) b->setChecked(false);
    };
    for (auto* c : {m_chip_subtipo_ex, m_chip_subtipo_mega, m_chip_subtipo_gx,
                    m_chip_subtipo_v, m_chip_subtipo_vmax, m_chip_subtipo_vstar,
                    m_chip_subtipo_single}) liga(c, p);
    for (auto* c : m_chips_elementais) liga(c, p);

    for (auto* c : {m_chip_trainer_item, m_chip_trainer_apoiador,
                    m_chip_trainer_estadio, m_chip_trainer_equipamento,
                    m_chip_trainer_acespec}) liga(c, t);

    for (auto* c : {m_chip_energia_basic, m_chip_energia_special}) liga(c, e);
}

dominio::CriteriosBusca DialogoBuscaAvancada::criteriosAtuais() const
{
    dominio::CriteriosBusca c;

    // 2.1 — Tipo
    if (m_chk_pokemon  ->isChecked()) c.supertipos << "Pokémon";
    if (m_chk_treinador->isChecked()) c.supertipos << "Trainer";
    if (m_chk_energia  ->isChecked()) c.supertipos << "Energy";

    // 2.2 — Subtipos
    if (m_chip_subtipo_ex    ->isChecked()) c.subtipos_pokemon << "EX";
    if (m_chip_subtipo_mega  ->isChecked()) c.subtipos_pokemon << "Mega";
    if (m_chip_subtipo_gx    ->isChecked()) c.subtipos_pokemon << "GX";
    if (m_chip_subtipo_v     ->isChecked()) c.subtipos_pokemon << "V";
    if (m_chip_subtipo_vmax  ->isChecked()) c.subtipos_pokemon << "VMAX";
    if (m_chip_subtipo_vstar ->isChecked()) c.subtipos_pokemon << "VSTAR";
    if (m_chip_subtipo_single->isChecked()) c.subtipos_pokemon << "SinglePrize";

    if (m_chip_trainer_item       ->isChecked()) c.subtipos_trainer << "Item";
    if (m_chip_trainer_apoiador   ->isChecked()) c.subtipos_trainer << "Supporter";
    if (m_chip_trainer_estadio    ->isChecked()) c.subtipos_trainer << "Stadium";
    if (m_chip_trainer_equipamento->isChecked()) c.subtipos_trainer << "Tool";
    if (m_chip_trainer_acespec    ->isChecked()) c.subtipos_trainer << "ACE SPEC";

    if (m_chip_energia_basic  ->isChecked()) c.subtipos_energia << "Basic";
    if (m_chip_energia_special->isChecked()) c.subtipos_energia << "Special";

    c.operador_subtipos = m_op_subtipos_e->isChecked()
        ? dominio::OperadorLogico::E
        : dominio::OperadorLogico::OU;

    // 2.3 — Tipos elementais (label em pt-br, mas API value em inglês)
    for (auto* chip : m_chips_elementais) {
        if (!chip->isChecked()) continue;
        const QString api = chip->property("api_value").toString();
        c.tipos_elementais << (api.isEmpty() ? chip->text() : api);
    }

    // 2.4 — Rotação
    if (m_rot_standard->isChecked()) {
        c.formato = dominio::FormatoRotacao::StandardAtual;
        c.marcas_regulacao = apresentacao::rotacao::janelaAtualDoSettings();
    } else if (m_rot_expandido->isChecked()) {
        c.formato = dominio::FormatoRotacao::Expandido;
        c.marcas_regulacao = dominio::regulacao::marcasExpandidas();
    } else if (m_rot_semlimites->isChecked()) {
        c.formato = dominio::FormatoRotacao::SemLimites;
    } else {
        c.formato = dominio::FormatoRotacao::Personalizado;
        for (auto* chip : m_chips_letras)
            if (chip->isChecked()) c.marcas_regulacao << chip->text();
    }

    // 2.5 — HP
    switch (m_combo_hp_operador->currentIndex()) {
        case 0: c.hp_operador = dominio::OperadorHp::MaiorOuIgual;    break;
        case 1: c.hp_operador = dominio::OperadorHp::MenorOuIgual;    break;
        case 2: c.hp_operador = dominio::OperadorHp::ExatamenteIgual; break;
        default: break;
    }
    c.hp_valor = m_spin_hp_valor->value();

    // 2.6 — Set / Raridade / Habilidade
    const QString set = m_combo_set->currentData().toString();
    if (!set.isEmpty()) c.sets << set;

    for (auto* item : m_lista_raridades->selectedItems())
        c.raridades << item->text();

    if      (m_hab_tem   ->isChecked()) c.tem_habilidade = dominio::FiltroHabilidade::Tem;
    else if (m_hab_naotem->isChecked()) c.tem_habilidade = dominio::FiltroHabilidade::NaoTem;
    else                                 c.tem_habilidade = dominio::FiltroHabilidade::Qualquer;

    return c;
}

void DialogoBuscaAvancada::onAplicar()
{
    emit aplicar(criteriosAtuais());
    accept();
}

void DialogoBuscaAvancada::onLimpar()
{
    m_chk_pokemon  ->setChecked(false);
    m_chk_treinador->setChecked(false);
    m_chk_energia  ->setChecked(false);

    for (auto* c : {m_chip_subtipo_ex, m_chip_subtipo_mega, m_chip_subtipo_gx,
                    m_chip_subtipo_v, m_chip_subtipo_vmax, m_chip_subtipo_vstar,
                    m_chip_subtipo_single, m_chip_trainer_item,
                    m_chip_trainer_apoiador, m_chip_trainer_estadio,
                    m_chip_trainer_equipamento, m_chip_trainer_acespec,
                    m_chip_energia_basic, m_chip_energia_special})
        c->setChecked(false);

    for (auto* chip : m_chips_elementais) chip->setChecked(false);
    for (auto* chip : m_chips_letras)     chip->setChecked(false);

    m_op_subtipos_ou->setChecked(true);
    m_rot_standard->setChecked(true);
    m_combo_hp_operador->setCurrentIndex(0);
    m_spin_hp_valor->setValue(0);
    m_combo_set->setCurrentIndex(0);
    m_lista_raridades->clearSelection();
    m_hab_qualquer->setChecked(true);
}

} // namespace apresentacao
