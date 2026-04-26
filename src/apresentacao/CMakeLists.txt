add_library(apresentacao STATIC
    ${CMAKE_SOURCE_DIR}/resources/recursos.qrc
    tema/tema.cpp
    tema/notificador.cpp
    janelas/janela_principal.cpp
    widgets/tela_inicial.cpp
    widgets/aba_pesquisa.cpp
    widgets/aba_carta.cpp
    widgets/grid_cartas.cpp
    widgets/painel_detalhe_carta.cpp
    widgets/painel_resultados_torneios.cpp
    widgets/popover_carta.cpp
    widgets/painel_lista_deck.cpp
    widgets/strip_cartas_deck.cpp
    widgets/painel_busca_cartas.cpp
    widgets/aba_deckbuilder.cpp
    widgets/aba_decks.cpp
    widgets/painel_sinergia.cpp
    configuracoes/idioma.cpp
    dialogos/dialogo_aviso_traducao.cpp
    dialogos/dialogo_busca_avancada.cpp
    dialogos/dialogo_configuracoes.cpp
    dialogos/dialogo_restart_idioma.cpp
    widgets/dialogo_escolher_deck.cpp
    widgets/dialogo_ajuda.cpp
    widgets/modelo_ajuda.cpp
    widgets/help_strings_gerado.cpp
    widgets/aba_vgc.cpp
    widgets/dialogo_resultado_validacao.cpp
    rotacao/notificador.cpp
    animacoes/animacao_hover.cpp
    animacoes/menu_animavel.cpp
    animacoes/fade_widget.cpp
)

target_include_directories(apresentacao PUBLIC ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(apresentacao PUBLIC
    dominio
    servico
    infraestrutura
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Charts
    Qt6::PrintSupport
)
