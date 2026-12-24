cmake_minimum_required(VERSION 3.21)
project(PShot VERSION 0.1.2 LANGUAGES CXX
        DESCRIPTION "Perspicio Screenshot - captura e edição rápida de tela do Perspicio OS")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(PSHOT_BUILD_TESTS "Compilar os testes automáticos" ON)

# Área de transferência que continua válida depois que a interface fecha (KDE, Wayland).
# AUTO = usa se encontrar, ON = exige (pacote Debian), OFF = desliga
set(PSHOT_KGUIADDONS AUTO CACHE STRING "KSystemClipboard (KF6GuiAddons): AUTO, ON ou OFF")

# Widgets só para o diálogo "Salvar como" nativo do sistema; a interface é toda QML.
find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Widgets DBus Svg Qml Quick QuickControls2)
include(GNUInstallDirs)
qt_standard_project_setup(REQUIRES 6.7)
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# ---------- Núcleo (sem interface) ----------
add_library(pshotcore STATIC
    src/core/frame.h src/core/frame.cpp
    src/core/annotation.h src/core/annotation.cpp
    src/core/exporter.h src/core/exporter.cpp
    src/core/capture.h src/core/capture.cpp
    src/core/clipboardkeeper.h src/core/clipboardkeeper.cpp
    src/core/clipboardholder.h src/core/clipboardholder.cpp
    src/core/settings.h src/core/settings.cpp
)
target_include_directories(pshotcore PUBLIC src)
target_link_libraries(pshotcore PUBLIC Qt6::Core Qt6::Gui Qt6::DBus)
target_compile_definitions(pshotcore PUBLIC PSHOT_VERSION="${PROJECT_VERSION}"
                                            QT_NO_CAST_FROM_ASCII QT_NO_URL_CAST_FROM_STRING)

if(NOT PSHOT_KGUIADDONS STREQUAL "OFF")
    if(PSHOT_KGUIADDONS STREQUAL "ON")
        find_package(KF6GuiAddons REQUIRED)
    else()
        find_package(KF6GuiAddons QUIET)
    endif()
    if(KF6GuiAddons_FOUND)
        target_link_libraries(pshotcore PUBLIC KF6::GuiAddons)
        target_compile_definitions(pshotcore PUBLIC HAVE_KGUIADDONS)
        message(STATUS "PShot: área de transferência via KSystemClipboard (KF6GuiAddons)")
    else()
        message(STATUS "PShot: KF6GuiAddons não encontrado, usando QClipboard")
    endif()
endif()

# ---------- Aplicativo ----------
qt_add_executable(pshot src/main.cpp)

qt_add_qml_module(pshot
    URI PShot
    VERSION 1.0
    DEPENDENCIES QtQuick
    SOURCES
        src/app/session.h src/app/session.cpp
        src/ui/shotimageprovider.h src/ui/shotimageprovider.cpp
        src/ui/iconprovider.h src/ui/iconprovider.cpp
        src/ui/livelayer.h src/ui/livelayer.cpp
    QML_FILES
        qml/Main.qml
        qml/Overlay.qml
        qml/SelectionFrame.qml
        qml/SizeLabel.qml
        qml/GlassBar.qml
        qml/IconButton.qml
        qml/Tip.qml
        qml/ActionBar.qml
        qml/EditBar.qml
        qml/StylePopup.qml
        qml/TextEntry.qml
)

qt_add_resources(pshot icons
    PREFIX "/pshot"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    FILES
        assets/pshot.svg
        assets/icons/copy.svg
        assets/icons/save.svg
        assets/icons/save-as.svg
        assets/icons/edit.svg
        assets/icons/close.svg
        assets/icons/crop.svg
        assets/icons/pen.svg
        assets/icons/arrow.svg
        assets/icons/rect.svg
        assets/icons/ellipse.svg
        assets/icons/text.svg
        assets/icons/highlight.svg
        assets/icons/pixelate.svg
        assets/icons/redact.svg
        assets/icons/undo.svg
        assets/icons/redo.svg
)

target_include_directories(pshot PRIVATE src src/app src/core src/ui)
target_link_libraries(pshot PRIVATE
    pshotcore Qt6::Core Qt6::Gui Qt6::Widgets Qt6::DBus Qt6::Svg Qt6::Qml Qt6::Quick Qt6::QuickControls2)

# A aparência (tema, cores, botões, painéis, avisos) vem do módulo QML Perspicio.UI
# (pacote qml6-module-perspicio-ui), instalado no sistema. O PShot não leva cópia da biblioteca.

# ---------- Instalação ----------
install(TARGETS pshot RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/pshot.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/org.perspicioos.pshot.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES docs/pshot.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES assets/pshot.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
foreach(size 16 22 24 32 48 64 128 256)
    if(EXISTS ${CMAKE_SOURCE_DIR}/assets/png/pshot-${size}.png)
        install(FILES assets/png/pshot-${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME pshot.png)
    endif()
endforeach()

# ---------- Testes ----------
if(PSHOT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
