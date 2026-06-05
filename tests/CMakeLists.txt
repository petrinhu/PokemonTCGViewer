# Testes unitários e de integração com QtTest.
# Cada teste é um executável independente registrado no CTest.

set(CMAKE_AUTOMOC ON)

function(adicionar_teste nome)
    set(arquivos ${ARGN})
    add_executable(${nome} ${arquivos})
    target_link_libraries(${nome} PRIVATE
        dominio
        infraestrutura
        servico
        Qt6::Core
        Qt6::Network
        Qt6::Sql
        Qt6::Test
    )
    target_include_directories(${nome} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${nome} COMMAND ${nome})
endfunction()

# Testes que envolvem widgets precisam adicionalmente de Qt6::Widgets +
# de linkagem com a camada de apresentacao.
function(adicionar_teste_widget nome)
    set(arquivos ${ARGN})
    add_executable(${nome} ${arquivos})
    target_link_libraries(${nome} PRIVATE
        dominio
        infraestrutura
        servico
        apresentacao
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Widgets
        Qt6::Test
    )
    target_include_directories(${nome} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${nome} COMMAND ${nome})
endfunction()

adicionar_teste(test_cliente_http test_cliente_http.cpp)
adicionar_teste(test_servico_paginacao test_servico_paginacao.cpp)
adicionar_teste(test_validacao_deck test_validacao_deck.cpp)
adicionar_teste(test_serializador_ptcgl test_serializador_ptcgl.cpp)
adicionar_teste(test_repositorio_decks_sqlite test_repositorio_decks_sqlite.cpp)
adicionar_teste_widget(test_aba_pesquisa_stop test_aba_pesquisa_stop.cpp)
adicionar_teste_widget(test_tema_qss test_tema_qss.cpp)
adicionar_teste_widget(test_aba_deckbuilder test_aba_deckbuilder.cpp)
adicionar_teste_widget(test_aba_decks test_aba_decks.cpp)
adicionar_teste(test_importador_limitless test_importador_limitless.cpp)
adicionar_teste(test_gerenciador_cache_cartas test_gerenciador_cache_cartas.cpp)
adicionar_teste(test_gerenciador_chaves test_gerenciador_chaves.cpp)
adicionar_teste(test_regulamentos test_regulamentos.cpp)
adicionar_teste(test_repositorio_cartas_scrydex test_repositorio_cartas_scrydex.cpp)
adicionar_teste(test_parsear_decklist_limitless test_parsear_decklist_limitless.cpp)
adicionar_teste(test_repositorio_resultados_limitless test_repositorio_resultados_limitless.cpp)
adicionar_teste(test_servico_sinergia test_servico_sinergia.cpp)
adicionar_teste_widget(test_painel_sinergia test_painel_sinergia.cpp)
adicionar_teste(test_exportador_pdf_decklist test_exportador_pdf_decklist.cpp)
adicionar_teste_widget(test_tema test_tema.cpp)
adicionar_teste_widget(test_dialogo_configuracoes_aparencia test_dialogo_configuracoes_aparencia.cpp)
adicionar_teste_widget(test_modelo_ajuda test_modelo_ajuda.cpp)
adicionar_teste_widget(test_dialogo_ajuda_v2 test_dialogo_ajuda_v2.cpp)
adicionar_teste(test_regulacao test_regulacao.cpp)
adicionar_teste(test_criterios_busca test_criterios_busca.cpp)
adicionar_teste(test_filtros_client test_filtros_client.cpp)
adicionar_teste(test_lucene_builder test_lucene_builder.cpp)
adicionar_teste(test_servico_consulta_criterios test_servico_consulta_criterios.cpp)
adicionar_teste_widget(test_dialogo_busca_avancada test_dialogo_busca_avancada.cpp)
adicionar_teste_widget(test_aba_pesquisa_avancada test_aba_pesquisa_avancada.cpp)
adicionar_teste_widget(test_aba_pesquisa_completer test_aba_pesquisa_completer.cpp)
adicionar_teste_widget(test_uaf_callbacks test_uaf_callbacks.cpp)
adicionar_teste_widget(test_janela_principal test_janela_principal.cpp)
adicionar_teste_widget(test_smoke_layout_alemao test_smoke_layout_alemao.cpp)
# F31: o qt_add_translations do binário principal embute os .qm em
# PokemonTCGViewer; o test target precisa do seu próprio para carregar
# o de_synthetic.qm via :/i18n/ no QTranslator::load.
qt_add_translations(test_smoke_layout_alemao
    TS_FILES ${CMAKE_SOURCE_DIR}/i18n/ptcgv_de_synthetic.ts
    LUPDATE_OPTIONS -no-obsolete -locations none
)
