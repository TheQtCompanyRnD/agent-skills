# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

cmake_minimum_required(VERSION 3.16)
project(basiclayouts LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick)

qt_standard_project_setup()

qt_add_executable(basiclayouts
    main.cpp
)

qt_add_qml_module(basiclayouts
    URI basiclayouts
    QML_FILES
        Main.qml
    SOURCES
        appbackend.h appbackend.cpp
)

# Base conf (platform default style) + Windows override via file selector.
qt_add_resources(basiclayouts "controls_conf"
    PREFIX "/"
    FILES
        qtquickcontrols2.conf
        +windows/qtquickcontrols2.conf
)

set_target_properties(basiclayouts PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

target_link_libraries(basiclayouts PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
)

install(TARGETS basiclayouts
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET basiclayouts
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
