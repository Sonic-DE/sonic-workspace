/*
    SPDX-FileCopyrightText: 2014 Daniel Vrátil <dvratil@redhat.com>
    SPDX-FileCopyrightText: 2019 David Edmundson <davidedmundson@kde.org>
    SPDX-FileCopyrightText: 2020 Andrey Butirsky <butirsky@gmail.com>
    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "keyboardlayout.h"

#include <QDataStream>
#include <QIODevice>

#include <SonicKeyboardLayout/KeyboardLayoutIpc.h>

#include <Sonic/Ipc/Client>
#include <Sonic/Ipc/Connection>
#include <Sonic/Logging/Log>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.keyboardlayout")

KeyboardLayout::KeyboardLayout(QObject *parent)
    : QObject(parent)
{
    const QString path = keyboardIpcSocketPath();
    if (path.isEmpty()) {
        sonicWarning() << "No safe location for the keyboard daemon's socket; layout switching is unavailable";
        return;
    }
    mClient = new Sonic::Ipc::Client(protocolVersion, maxFramePayload, this);
    // Follows the keyboard daemon across restarts; the login screen has none and just waits
    mClient->setReconnectInterval(2000);
    connect(mClient, &Sonic::Ipc::Client::connected, this, &KeyboardLayout::onConnected);
    connect(mClient, &Sonic::Ipc::Client::versionRejected, this, [this](quint16 serverVersion) {
        sonicWarning() << "The keyboard daemon speaks protocol" << serverVersion << "; layout switching is unavailable";
        mLayoutsList.clear();
        Q_EMIT layoutsListChanged();
    });
    mClient->connectToServer(path);
}

KeyboardLayout::~KeyboardLayout() = default;

void KeyboardLayout::switchToNextLayout()
{
    send(SWITCH_NEXT);
}

void KeyboardLayout::switchToPreviousLayout()
{
    send(SWITCH_PREVIOUS);
}

void KeyboardLayout::setLayout(uint index)
{
    QByteArray payload;
    {
        QDataStream s(&payload, QIODevice::WriteOnly);
        s << quint32(index);
    }
    send(SET_LAYOUT, payload);
}

void KeyboardLayout::send(qint32 message, const QByteArray &payload)
{
    if (mConnection) {
        mConnection->send(message, payload);
    }
}

void KeyboardLayout::onConnected(Sonic::Ipc::Connection *connection)
{
    mConnection = connection;
    connect(connection, &Sonic::Ipc::Connection::frameReceived, this, &KeyboardLayout::handleFrame);
    connect(connection, &Sonic::Ipc::Connection::disconnected, this, [this, connection] {
        if (mConnection == connection) {
            mConnection = nullptr;
        }
    });
    send(HELLO);
}

void KeyboardLayout::handleFrame(quint32 type, const QByteArray &payload)
{
    QDataStream in(payload);

    switch (Msg(type)) {
    case HELLO_REPLY: {
        bool accepted = false;
        in >> accepted;
        if (!accepted) {
            sonicWarning() << "The keyboard daemon refused the connection";
        }
        break;
    }
    case LAYOUTS_REPLY:
    case LAYOUTS_CHANGED: {
        QVector<LayoutEntry> entries;
        in >> entries;
        mLayoutsList.clear();
        for (const LayoutEntry &entry : std::as_const(entries)) {
            mLayoutsList.append(LayoutNames{entry.shortName, entry.displayName, entry.longName});
        }
        Q_EMIT layoutsListChanged();
        break;
    }
    case LAYOUT_REPLY:
    case LAYOUT_CHANGED: {
        quint32 index = 0;
        in >> index;
        if (mLayout != index) {
            mLayout = index;
            Q_EMIT layoutChanged();
        }
        break;
    }
    default:
        sonicWarning() << "Unknown message" << type << "from the keyboard daemon";
        break;
    }
}

#include "moc_keyboardlayout.cpp"
