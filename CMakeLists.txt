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

# T4: AddressSanitizer + UndefinedBehaviorSanitizer. Build separado
# (ex.: -B build_asan -DSANITIZE=ON) para rodar a suíte de testes e pegar
# use-after-free / leaks / UB headless, sem precisar da UI.
option(SANITIZE "Compila e linka com ASan + UBSan (T4)" OFF)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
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
    LinguistTools
)

find_package(OpenSSL REQUIRED)

# Subdiretórios por camada
add_subdirectory(src/dominio)
add_subdirectory(src/infraestrutura)
add_subdirectory(src/servico)
add_subdirectory(src/apresentacao)
add_subdirectory(src/main)

# F31: i18n via Qt Linguist. Os .ts ficam em i18n/, os .qm gerados são
# embutidos automaticamente em :/i18n/ pelo qt_add_translations.
set(F31_TS_FILES
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_pt_BR.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_en.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_ja_JP.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_de_DE.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_fr_FR.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_es_419.ts
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_es_ES.ts
    # F31 Task 2: locale sintético usado APENAS pelo
    # test_smoke_layout_alemao (UPPERCASE × 1.4). Embutido em produção
    # mas não exposto no seletor de UI do DialogoConfiguracoes.
    ${CMAKE_SOURCE_DIR}/i18n/ptcgv_de_synthetic.ts
)
qt_add_translations(PokemonTCGViewer
    TS_FILES ${F31_TS_FILES}
    LUPDATE_OPTIONS -no-obsolete -locations none
)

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
