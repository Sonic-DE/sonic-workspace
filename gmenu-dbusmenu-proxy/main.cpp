/*
    SPDX-FileCopyrightText: 2018 Kai Uwe Broulik <kde@privat.broulik.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include <QGuiApplication>

#include <KAboutData>
#include <KCrash>
#include <KDBusService>
#include <KWindowSystem>

#include "config-workspace.h"
#include "menuproxy.h"

#include <Sonic/Logging/Logging>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.gmenudbusmenuproxy")

using namespace Qt::StringLiterals;

int main(int argc, char **argv)
{
    Sonic::Logging::install();
    qputenv("QT_QPA_PLATFORM", "xlibre;xcb");

    QGuiApplication::setDesktopSettingsAware(false);
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);

    QGuiApplication app(argc, argv);

    KAboutData about(QStringLiteral("gmenudbusmenuproxy"), QString(), QStringLiteral(WORKSPACE_VERSION_STRING));
    KAboutData::setApplicationData(about);

    KCrash::initialize();

    app.setQuitOnLastWindowClosed(false);

    KDBusService service(KDBusService::Unique);
    MenuProxy proxy;

    return app.exec();
}
