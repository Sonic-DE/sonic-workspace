# SPDX-FileCopyrightText: 2024 Fushan Wen <qydwhotmail@gmail.com>
# SPDX-License-Identifier: BSD-3-Clause

ecm_add_qml_module(keyboardindicatorplugin URI org.kde.plasma.private.keyboardindicator GENERATE_PLUGIN_SOURCE)
target_sources(keyboardindicatorplugin
    PRIVATE
        keystate.cpp keystate.h
)
target_link_libraries(keyboardindicatorplugin
    PRIVATE
        Qt::Qml
        KF6::GuiAddons
        Sonic::Logging
)
ecm_finalize_qml_module(keyboardindicatorplugin)

if (BUILD_TESTING)
    add_subdirectory(autotests)
endif()
