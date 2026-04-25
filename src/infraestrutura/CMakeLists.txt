add_library(infraestrutura STATIC
    seguranca/gerenciador_chaves.cpp
    cache/gerenciador_banco_dados.cpp
    cache/gerenciador_cache_cartas.cpp
    rede/cliente_http.cpp
    repositorios/repositorio_cartas_tcgdex.cpp
    repositorios/repositorio_cartas_scrydex.cpp
    repositorios/repositorio_cartas_composto.cpp
    repositorios/repositorio_resultados_limitless.cpp
    repositorios/repositorio_decklists_limitless.cpp
    repositorios/repositorio_decks_sqlite.cpp
    repositorios/importador_limitless_http.cpp
    repositorios/parsear_decklist_limitless.cpp
)


target_include_directories(infraestrutura PUBLIC ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(infraestrutura PUBLIC
    dominio
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Sql
    OpenSSL::Crypto
)
