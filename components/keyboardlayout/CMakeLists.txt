ecm_add_qml_module(keyboardlayoutplugin URI "org.kde.plasma.workspace.keyboardlayout" VERSION 1.0 GENERATE_PLUGIN_SOURCE)

qt_add_dbus_interface(keyboardlayoutplugin_SRCS "${KWIN_VIRTUALKEYBOARD_INTERFACE}" virtualkeyboard_interface)

target_sources(keyboardlayoutplugin PRIVATE
    keyboardlayout.cpp keyboardlayout.h
    layoutnames.cpp layoutnames.h
    virtualkeyboard.cpp virtualkeyboard.h
    ${keyboardlayoutplugin_SRCS}
)

# The keyboard daemon's protocol, installed by sonic-win
find_path(SONIC_KEYBOARD_LAYOUT_INCLUDE_DIR SonicKeyboardLayout/KeyboardLayoutIpc.h)
if(NOT SONIC_KEYBOARD_LAYOUT_INCLUDE_DIR)
    message(FATAL_ERROR "SonicKeyboardLayout/KeyboardLayoutIpc.h from sonic-win was not found")
endif()
target_include_directories(keyboardlayoutplugin PRIVATE ${SONIC_KEYBOARD_LAYOUT_INCLUDE_DIR})

target_link_libraries(keyboardlayoutplugin PRIVATE Qt::Core
                                           Qt::DBus
                                           Qt::Qml
                                           Sonic::Ipc
                                           Sonic::Logging)

ecm_finalize_qml_module(keyboardlayoutplugin)
