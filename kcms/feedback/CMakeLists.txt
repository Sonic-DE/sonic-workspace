add_definitions(-DTRANSLATION_DOMAIN=\"kcm_feedback\")

kcmutils_add_qml_kcm(kcm_feedback SOURCES feedback.cpp feedback.h)

kcmutils_generate_module_data(kcm_feedback
    MODULE_DATA_HEADER feedbackdata.h
    MODULE_DATA_CLASS_NAME FeedbackData
    SETTINGS_HEADERS feedbacksettings.h
    SETTINGS_CLASSES FeedbackSettings
)
kconfig_add_kcfg_files(kcm_feedback feedbacksettings.kcfgc GENERATE_MOC)
target_link_libraries(kcm_feedback PRIVATE
    Qt::Qml
    KF6::I18n
    KF6::KCMUtils
    KF6::KCMUtilsQuick
    KF6::UserFeedbackCore
    Sonic::Logging
)

install(FILES feedbacksettings.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})
