/*
    SPDX-FileCopyrightText: 2022 Marco Martin <mart@kde.org>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include <QObject>

#include <QApplication>
#include <QScreen>

#include "../screenpool.h"

#include <Sonic/Logging/Log>

SONIC_LOGGING_COMPONENT("org.sonicde.sonicshell.tests.screenpool")

class ScreenPoolTester : public QObject
{
    Q_OBJECT
public:
    explicit ScreenPoolTester(QObject *parent = nullptr);

private:
    void handleScreenRemoved(QScreen *screen);
    void handleScreenOrderChanged(QList<QScreen *> screens);

    ScreenPool *m_screenPool = nullptr;
};

ScreenPoolTester::ScreenPoolTester(QObject *parent)
    : QObject(parent)
    , m_screenPool(new ScreenPool)
{
    connect(m_screenPool, &ScreenPool::screenRemoved, this, &ScreenPoolTester::handleScreenRemoved);
    connect(m_screenPool, &ScreenPool::screenOrderChanged, this, &ScreenPoolTester::handleScreenOrderChanged);

    sonicWarning() << "Screenpool started";
    sonicWarning() << m_screenPool;
}

void ScreenPoolTester::handleScreenRemoved(QScreen *screen)
{
    sonicWarning() << "SCREEN REMOVED, not reacting yet" << screen;
    sonicWarning() << m_screenPool;
}

void ScreenPoolTester::handleScreenOrderChanged(QList<QScreen *> screens)
{
    sonicWarning() << "SCREEN ORDER CHANGED:" << screens;
    sonicWarning() << m_screenPool;
}

Q_DECL_EXPORT int main(int argc, char *argv[])
{
    QGuiApplication::setApplicationDisplayName(QStringLiteral("ScreenPool test"));

    QApplication app(argc, argv);

    ScreenPoolTester screenPoolTester;

    return app.exec();
}

#include "screenpooltest.moc"
