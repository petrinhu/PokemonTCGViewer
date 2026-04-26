add_library(dominio STATIC
    entidades/carta_pokemon.cpp
    entidades/ataque.cpp
    entidades/fraqueza.cpp
    entidades/resistencia.cpp
    entidades/resultado_competitivo.cpp
    entidades/regulamentos.cpp
    regulacao.cpp
    criterios_busca.cpp
    filtros_client.cpp
    lucene_builder.cpp
)

target_include_directories(dominio PUBLIC ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(dominio PUBLIC Qt6::Core)
