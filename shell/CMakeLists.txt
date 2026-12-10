set(USE_SCRIPTING 1)

add_library(sonicshellmigration STATIC legacyshellmigration.cpp)
set_target_properties(sonicshellmigration PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(sonicshellmigration PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sonicshellmigration PUBLIC Qt::Core)

configure_file(config-ktexteditor.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-ktexteditor.h )

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config-plasma.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-plasma.h)

add_definitions(-DPLASMA_DEPRECATED=)

set(scripting_SRC
    scripting/appinterface.cpp
    scripting/applet.cpp
    scripting/containment.cpp
    scripting/configgroup.cpp
    scripting/panel.cpp
    scripting/scriptengine.cpp
    scripting/scriptengine_v1.cpp
    scripting/widget.cpp
)

set(sonicshell_dbusXML dbus/org.sonicde.SonicShell.xml)
qt_add_dbus_adaptor(scripting_SRC ${sonicshell_dbusXML} shellcorona.h ShellCorona sonicshelladaptor)

# Third-party programs call the shell by its Plasma name. Not installed: that file belongs to Plasma.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${sonicshell_dbusXML})
file(READ ${sonicshell_dbusXML} plasmashell_dbusContent)
string(REPLACE "org.sonicde.SonicShell" "org.kde.PlasmaShell" plasmashell_dbusContent "${plasmashell_dbusContent}")
set(plasmashell_dbusXML ${CMAKE_CURRENT_BINARY_DIR}/org.kde.PlasmaShell.xml)
file(CONFIGURE OUTPUT ${plasmashell_dbusXML} CONTENT "${plasmashell_dbusContent}" @ONLY)
qt_add_dbus_adaptor(scripting_SRC ${plasmashell_dbusXML} shellcorona.h ShellCorona plasmashelladaptor)

ecm_qt_declare_logging_category(sonicshell HEADER debug.h
                                               IDENTIFIER PLASMASHELL
                                                CATEGORY_NAME org.sonicde.sonicshell
                                               DEFAULT_SEVERITY Info
                                                DESCRIPTION "Sonic Shell"
                                               EXPORT PLASMAWORKSPACE)

ecm_qt_declare_logging_category(sonicshell HEADER screenpool-debug.h
                                               IDENTIFIER SCREENPOOL
                                                CATEGORY_NAME org.sonicde.sonicshell.screenpool
                                               DEFAULT_SEVERITY Info
                                                DESCRIPTION "Sonic Shell screenpool"
                                               EXPORT PLASMAWORKSPACE
                                           )
set (plasma_shell_SRCS
    alternativeshelper.cpp
    autohidescreenedge.cpp
    main.cpp
    containmentconfigview.cpp
    currentcontainmentactionsmodel.cpp
    desktopview.cpp
    panelview.cpp
    panelconfigview.cpp
    panelshadows.cpp
    shellcorona.cpp
    retiredrunners.cpp
    osd.cpp
    strutmanager.cpp
    debug.cpp
    screenpool-debug.cpp
    screenpool.cpp
    softwarerendernotifier.cpp
    themecomponentrepaircoordinator.cpp
    themecomponentrepaircoordinator.h
    shellcontainmentconfig.cpp
    ${scripting_SRC}
)

kconfig_add_kcfg_files(plasma_shell_SRCS ../kcms/colors/colorssettings.kcfgc GENERATE_MOC)

add_executable(sonicshell)

ecm_add_qml_module(sonicshell
    URI "org.sonicde.sonicshell"
    GENERATE_PLUGIN_SOURCE
    DEPENDENCIES QtQuick
)

ecm_add_qml_module(sonicshell_osd
    URI "org.sonicde.sonicshell.osd"
    GENERATE_PLUGIN_SOURCE
    DEPENDENCIES QtQuick
)
ecm_target_qml_sources(sonicshell_osd SOURCES
    qml/Osd.qml
    qml/OsdItem.qml
)
ecm_finalize_qml_module(sonicshell_osd)

target_sources(sonicshell_osd PRIVATE
    osdwindow.cpp
    osdwindow.h
)

target_link_libraries(sonicshell_osd PRIVATE
    Plasma::PlasmaQuick
)

if (Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
    set(private_code_option  "PRIVATE_CODE")
endif()

target_sources(sonicshell PRIVATE ${plasma_shell_SRCS})

target_link_libraries(sonicshell PRIVATE
 KF6::ConfigCore # Activate KRunner on the desktop
 KF6::ConfigGui
 KF6::CoreAddons
 KF6::Crash
 KF6::DBusAddons
 KF6::GlobalAccel
 KF6::GuiAddons
 KF6::I18n
 KF6::KIOCore
 KF6::Package
 KF6::Notifications
 KF6::Service
 KF6::Solid
 KF6::StatusNotifierItem
 KF6::Svg
 KF6::WidgetsAddons
 KF6::WindowSystem
 KF6::XmlGui
 Plasma::Activities
 Plasma::Plasma
 Plasma::PlasmaQuick
 PW::KWorkspace
 PW::KLookAndFeel
 Qt::GuiPrivate # qpa/qplatformwindow_p.h
 Qt::Quick
 Qt::DBus
)
target_link_libraries(sonicshell PRIVATE KF6::ConfigQml sonicshellmigration)

target_include_directories(sonicshell PRIVATE "${CMAKE_BINARY_DIR}")
target_compile_definitions(sonicshell PRIVATE -DPROJECT_VERSION="${PROJECT_VERSION}")

target_link_libraries(sonicshell PRIVATE XCB::XCB XCB::RANDR)

if(PROJECT_VERSION_PATCH GREATER_EQUAL 80 OR PROJECT_VERSION_MINOR GREATER_EQUAL 80)
    target_link_libraries(sonicshell PRIVATE KF6::KIOGui)
endif()

configure_file(org.sonicde.sonicshell.desktop.cmake ${CMAKE_CURRENT_BINARY_DIR}/org.sonicde.sonicshell.desktop @ONLY)

install(TARGETS sonicshell ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.sonicde.sonicshell.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.sonicde.sonicshell.desktop DESTINATION ${KDE_INSTALL_AUTOSTARTDIR})
install(FILES sonicshell.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
install( FILES dbus/org.sonicde.SonicShell.xml DESTINATION ${KDE_INSTALL_DBUSINTERFACEDIR} )

ecm_install_configured_files(INPUT sonic-sonicshell.service.in @ONLY DESTINATION  ${KDE_INSTALL_SYSTEMDUSERUNITDIR})

add_subdirectory(packageplugins)
if(BUILD_TESTING)
   add_subdirectory(autotests)
   add_subdirectory(tests)
endif()

add_subdirectory(kconf_update)
