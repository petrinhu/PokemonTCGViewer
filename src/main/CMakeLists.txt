qt_add_executable(PokemonTCGViewer
    main.cpp
    ${CMAKE_SOURCE_DIR}/resources/recursos.qrc
)

target_link_libraries(PokemonTCGViewer PRIVATE
    dominio
    infraestrutura
    servico
    apresentacao
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

set_target_properties(PokemonTCGViewer PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
