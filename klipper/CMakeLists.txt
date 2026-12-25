set(KLIPPER_VERSION_STRING ${PROJECT_VERSION})
add_definitions(-DTRANSLATION_DOMAIN=\"klipper\")

set(libklipper_common_SRCS
    klipper.cpp
    urlgrabber.cpp urlgrabber.h
    configdialog.cpp configdialog.h
    historycycler.cpp historycycler.h
    historyitem.cpp historyitem.h
    historymodel.cpp
    klipperpopup.cpp
    actionstreewidget.cpp
    editactiondialog.cpp
    editcommanddialog.cpp
    clipcommandprocess.cpp
    updateclipboardjob.cpp
    utils.cpp
    systemclipboard.cpp
    sonic_logging_component.cpp
)

configure_file(config-klipper.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-klipper.h )

kconfig_add_kcfg_files(libklipper_common_SRCS klippersettings.kcfgc)

add_library(klipper SHARED ${libklipper_common_SRCS})
generate_export_header(klipper)
target_link_libraries(klipper
    Qt::Concurrent
    Qt::DBus
    Qt::Sql
    Qt::Widgets
    KF6::ConfigGui
    KF6::CoreAddons
    KF6::GuiAddons
    KF6::GlobalAccel
    KF6::I18n
    KF6::IconThemes
    KF6::IconWidgets
    KF6::KIOWidgets
    KF6::Notifications
    KF6::Prison
    KF6::Service
    KF6::WidgetsAddons
    KF6::WindowSystem
    KF6::XmlGui
    Plasma::PlasmaQuick
    ZLIB::ZLIB
)

target_link_libraries(klipper XCB::XCB XCB::AUX Sonic::Logging)

set_target_properties(klipper PROPERTIES
                      VERSION ${PROJECT_VERSION}
                      SOVERSION ${PROJECT_VERSION_MAJOR})
install(TARGETS klipper ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

add_subdirectory(declarative)

install(FILES org.kde.klipper.desktop DESTINATION ${KDE_INSTALL_APPDIR})

if(BUILD_TESTING)
   add_subdirectory(autotests)
endif()

add_subdirectory(kconf_update)
