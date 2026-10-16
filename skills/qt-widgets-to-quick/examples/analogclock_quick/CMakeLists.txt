# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

cmake_minimum_required(VERSION 3.16)
project(analogclock LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick CanvasPainter)

qt_standard_project_setup()

qt_add_executable(analogclock
    main.cpp
)

qt_add_qml_module(analogclock
    URI analogclock
    SOURCES
        analogclock.cpp analogclock.h
        analogclockrenderer.cpp analogclockrenderer.h
    QML_FILES
        Main.qml
)

set_target_properties(analogclock PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

target_link_libraries(analogclock PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::CanvasPainter
)

install(TARGETS analogclock
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET analogclock
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
