add_library(servico STATIC
    servico_consulta_cartas.cpp
    servico_resultados_competitivos.cpp
    servico_deckbuilder.cpp
    serializador_ptcgl.cpp
    servico_sinergia.cpp
    exportador_pdf_decklist.cpp
)

target_include_directories(servico PUBLIC ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(servico PUBLIC
    dominio
    Qt6::Core
)
