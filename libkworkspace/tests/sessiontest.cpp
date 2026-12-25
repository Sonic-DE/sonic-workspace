/*
    SPDX-FileCopyrightText: 2019 David Edmundson <davidedmundson@kde.org>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include <sessionmanagement.h>

#include <QCoreApplication>
#include <QEventLoop>

#include <Sonic/Logging/Log>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.tests.session")

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    auto session = new SessionManagement(&app);

    QEventLoop e;
    if (session->state() == SessionManagement::State::Loading) {
        QObject::connect(session, &SessionManagement::stateChanged, &e, &QEventLoop::quit);
        e.exec();
    }

    sonicDebug() << session->state();
    sonicDebug() << "canShutdown" << session->canShutdown();
    sonicDebug() << "canReboot" << session->canReboot();
    sonicDebug() << "canLogout" << session->canLogout();
    sonicDebug() << "canSuspend" << session->canSuspend();
    sonicDebug() << "canHibernate" << session->canHibernate();
    sonicDebug() << "canSwitchUser" << session->canSwitchUser();
    sonicDebug() << "canLock" << session->canLock();
    sonicDebug() << "canSwitchUser" << session->canSwitchUser();
}
