# SPDX-License-Identifier: BSD-2-Clause
# SPDX-FileCopyrightText: 2024 Kai Uwe Broulik <kde@broulik.de>

add_definitions(-DTRANSLATION_DOMAIN=\"kded_geotimezoned\")

set(geotimezoned_SRCS
    geotimezonemodule.cpp
    geotimezonemodule.h
)
qt_add_dbus_interface(geotimezoned_SRCS org.freedesktop.timedated1.xml timedated_interface)

kcoreaddons_add_plugin(geotimezoned
    SOURCES
    ${geotimezoned_SRCS}
    INSTALL_NAMESPACE "kf6/kded"
)

kconfig_target_kcfg_file(geotimezoned
    FILE geotimezonedstate.kcfg
    CLASS_NAME GeotimezonedState
    MUTATORS
)

target_link_libraries(geotimezoned
    Qt6::DBus
    Qt6::Network
    KF6::DBusAddons
    KF6::ConfigGui
    KF6::CoreAddons
    KF6::I18n
    KF6::NetworkManagerQt
    Sonic::Logging
)
