kcoreaddons_add_plugin(plasma_containmentactions_paste SOURCES paste.cpp paste.h INSTALL_NAMESPACE "plasma/containmentactions")
target_link_libraries(plasma_containmentactions_paste
    Qt::Gui
    Qt::Widgets
    Plasma::Plasma
    Plasma::PlasmaQuick
    KF6::KIOCore
    Sonic::Logging
)

set_target_properties(plasma_containmentactions_paste PROPERTIES
    OUTPUT_NAME org.kde.paste
)
