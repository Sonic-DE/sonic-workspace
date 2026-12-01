# SPDX-FileCopyrightText: 2026 SonicDE contributors
# SPDX-License-Identifier: GPL-2.0-or-later
add_definitions(-DTRANSLATION_DOMAIN=\"plasma_runner_filesearch\")

add_executable(filesearchrunner
    main.cpp
    filesearchrunner.cpp
    filesearchrunner.h
    filenameindex.cpp
    filenameindex.h
)

target_link_libraries(filesearchrunner
  KF6::Runner
  KF6::KIOWidgets
  KF6::I18n
  KF6::Crash
  Sonic::Logging
)

install(TARGETS filesearchrunner DESTINATION ${KDE_INSTALL_LIBEXECDIR})

install(
  FILES plasma-runner-filesearch.desktop
  DESTINATION "${KDE_INSTALL_DATAROOTDIR}/krunner/ipcplugins"
)

# Started by the launcher the first time it searches; no session or service manager involved.
sonic_ipc_install_service(NAME org.sonicde.runners.filesearch
    EXECUTABLE ${KDE_INSTALL_FULL_LIBEXECDIR}/filesearchrunner
)

if(BUILD_TESTING)
    ecm_add_test(filenameindextest.cpp filenameindex.cpp
        TEST_NAME filesearchrunner-filenameindex
        LINK_LIBRARIES Qt::Test)
endif()
