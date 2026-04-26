cmake_minimum_required(VERSION 3.16)
project(PokemonTCGViewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Flags de compilação rigorosas
add_compile_options(-Wall -Wextra -Wpedantic)

# Hardening do binário (H1)
add_compile_options(-fstack-protector-strong -fPIE)
add_link_options(-pie -Wl,-z,relro,-z,now)

option(STRICT_BUILD "Trata todos os avisos como erros e ativa análises extras" OFF)
if(STRICT_BUILD)
    add_compile_options(-Werror -Wshadow -Wnull-dereference -Wdouble-promotion
                        -Wformat=2 -Wimplicit-fallthrough -Wno-unused-parameter)
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Sql
    Charts
    PrintSupport
    Test
)

find_package(OpenSSL REQUIRED)

# Subdiretórios por camada
add_subdirectory(src/dominio)
add_subdirectory(src/infraestrutura)
add_subdirectory(src/servico)
add_subdirectory(src/apresentacao)
add_subdirectory(src/main)

# Testes: ligados via -DBUILD_TESTING=ON (default ON pelo módulo CTest).
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

include(GNUInstallDirs)

install(TARGETS PokemonTCGViewer
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

foreach(SZ 16 22 24 32 48 64 128 256 512)
    install(FILES ${CMAKE_SOURCE_DIR}/resources/icones/app_${SZ}.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${SZ}x${SZ}/apps
        RENAME PokemonTCGViewer.png
    )
endforeach()

install(FILES ${CMAKE_SOURCE_DIR}/resources/desktop/PokemonTCGViewer.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
