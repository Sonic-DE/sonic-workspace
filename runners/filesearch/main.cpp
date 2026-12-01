/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filesearchrunner.h"

#include <KAboutData>
#include <KCrash>
#include <KLocalizedString>

#include <Sonic/Logging/Logging>

#include <QApplication>
#include <QDir>

#include "config-workspace.h"

SONIC_LOGGING_COMPONENT("org.sonicde.runners.filesearch")

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication app(argc, argv); // opening files may show error or "open with" dialogs
    Sonic::Logging::install();

    KAboutData about(QStringLiteral("filesearchrunner"), i18n("File Search"), QStringLiteral(WORKSPACE_VERSION_STRING));
    KAboutData::setApplicationData(about);
    KCrash::initialize();

    FileSearchRunner runner(QDir::homePath());
    // Runs once per user: a second copy finds the service running and leaves.
    if (!runner.listen()) {
        return 1;
    }
    return app.exec();
}
