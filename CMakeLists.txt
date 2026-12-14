cmake_minimum_required(VERSION 3.16)
project(GestorImoveis VERSION 1.1.0 LANGUAGES CXX)

# Identificação pública do aplicativo. Não a altere depois de distribuir o
# Flatpak: é por ela que o sistema reconhece instalações e atualizações.
set(GESTOR_IMOVEIS_APP_ID "br.com.Gadelha.GestorImoveis")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)   # gera ui_*.h a partir dos arquivos .ui
set(CMAKE_AUTORCC ON)   # incorpora ícones e outros recursos ao executável
set(CMAKE_INCLUDE_CURRENT_DIR ON)  # permite que os .ui encontrem os headers das telas

find_package(Qt6 REQUIRED COMPONENTS Widgets)
include(GNUInstallDirs)

add_executable(GestorImoveis WIN32 MACOSX_BUNDLE
    main.cpp
    recursos.qrc
    sistema.h            sistema.cpp
    rotuloimagem.h       calendarioreservas.h
    telalogin.h          telalogin.cpp          telalogin.ui
    mainwindow.h         mainwindow.cpp         mainwindow.ui
    paginapainel.h       paginapainel.cpp       paginapainel.ui
    paginaimoveis.h      paginaimoveis.cpp      paginaimoveis.ui
    paginareservas.h     paginareservas.cpp     paginareservas.ui
    paginaclientes.h     paginaclientes.cpp     paginaclientes.ui
    paginarelatorios.h   paginarelatorios.cpp   paginarelatorios.ui
    # Classes da equipe (somente incluídas pelo sistema.cpp)
    classes/data.hpp  classes/hospede.hpp  classes/reserva.hpp  classes/imovel.hpp
    classes/plataforma.hpp  classes/gerenciador_canais.hpp
)

target_link_libraries(GestorImoveis PRIVATE Qt6::Widgets)

# Metadados e alertas úteis durante a compilação. O executável permanece uma
# aplicação gráfica tanto no Windows quanto no Linux (sem janela de terminal).
set_target_properties(GestorImoveis PROPERTIES
    OUTPUT_NAME "GestorImoveis"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "${GESTOR_IMOVEIS_APP_ID}"
    MACOSX_BUNDLE_BUNDLE_NAME "Gestor de Imóveis"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(GestorImoveis PRIVATE /W4 /permissive-)
else()
    target_compile_options(GestorImoveis PRIVATE -Wall -Wextra -Wpedantic)
endif()

# "cmake --install" passa a criar uma estrutura pronta para distribuição.
# Em Windows e macOS, o próprio Qt copia as DLLs/frameworks e os plugins
# necessários ao lado do programa; assim o usuário final não precisa instalar
# Qt antes de executar o pacote.
install(TARGETS GestorImoveis
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Registro no menu de aplicativos de ambientes Linux (GNOME, KDE, Cinnamon...).
# O executável é instalado em /usr/bin e o ícone acompanha o atalho.
if(UNIX AND NOT APPLE)
    if(FLATPAK)
        set(GESTOR_IMOVEIS_DESKTOP_FILE packaging/${GESTOR_IMOVEIS_APP_ID}.desktop)
        set(GESTOR_IMOVEIS_ICON_NAME ${GESTOR_IMOVEIS_APP_ID})
        install(FILES packaging/${GESTOR_IMOVEIS_APP_ID}.metainfo.xml
            DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo
        )
    else()
        set(GESTOR_IMOVEIS_DESKTOP_FILE packaging/GestorImoveis.desktop)
        set(GESTOR_IMOVEIS_ICON_NAME gestorimoveis)
    endif()

    install(FILES ${GESTOR_IMOVEIS_DESKTOP_FILE}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    install(FILES assets/logo_gestor.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME ${GESTOR_IMOVEIS_ICON_NAME}.svg
    )
endif()

if(WIN32 OR APPLE)
    qt_generate_deploy_app_script(
        TARGET GestorImoveis
        FILENAME_VARIABLE qt_deploy_script
    )
    install(SCRIPT ${qt_deploy_script})
endif()

# Cria pacotes nativos com o comando "cpack --config build/CPackConfig.cmake".
set(CPACK_PACKAGE_NAME "GestorImoveis")
set(CPACK_PACKAGE_VENDOR "UFPB")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Gestor integrado de imóveis e reservas")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "GestorImoveis")
set(CPACK_PACKAGE_FILE_NAME "GestorImoveis-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

if(WIN32)
    # ZIP inclui GestorImoveis.exe, DLLs Qt e plugins por meio do script acima.
    set(CPACK_GENERATOR "ZIP")
elseif(UNIX AND NOT APPLE)
    # DEB declara automaticamente as bibliotecas de que o executável precisa.
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "UFPB")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
else()
    set(CPACK_GENERATOR "DragNDrop")
endif()

include(CPack)
