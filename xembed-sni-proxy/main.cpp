/*
    Main
    SPDX-FileCopyrightText: 2015 David Edmundson <davidedmundson@kde.org>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include <QGuiApplication>

#include "fdoselectionmanager.h"

#include "config-workspace.h"
#include "snidbus.h"
#include "xcbutils.h"

#ifdef None
#ifndef FIXX11H_None
#define FIXX11H_None
inline constexpr XID XNone = None;
#undef None
inline constexpr XID None = XNone;
#endif
#undef None
#endif

#include <QDBusMetaType>

#include <KAboutData>
#include <KCrash>
#include <KDBusService>
#include <KWindowSystem>

#include <Sonic/Logging/Logging>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.xembedsniproxy")

namespace Xcb
{
Xcb::Atoms *atoms;
Xcb::TrayVisual *trayVisual;
}

int main(int argc, char **argv)
{
    // the whole point of this is to interact with X, if we are in any other session, force trying to connect to X
    // if the QPA can't load xcb, this app is useless anyway.
    Sonic::Logging::install();
    qputenv("QT_QPA_PLATFORM", "xlibre;xcb");

    QGuiApplication::setDesktopSettingsAware(false);
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);

    QGuiApplication app(argc, argv);

    KAboutData about(QStringLiteral("xembedsniproxy"), QString(), QStringLiteral(WORKSPACE_VERSION_STRING));
    KAboutData::setApplicationData(about);

    KCrash::initialize();

    app.setQuitOnLastWindowClosed(false);

    qDBusRegisterMetaType<KDbusImageStruct>();
    qDBusRegisterMetaType<KDbusImageVector>();
    qDBusRegisterMetaType<KDbusToolTipStruct>();

    Xcb::atoms = new Xcb::Atoms();
    Xcb::trayVisual = new Xcb::TrayVisual();

    KDBusService service(KDBusService::Unique);
    FdoSelectionManager manager;

    auto rc = app.exec();

    delete Xcb::atoms;
    delete Xcb::trayVisual;
    return rc;
}
