/*
    SPDX-FileCopyrightText: 2014 Daniel Vrátil <dvratil@redhat.com>
    SPDX-FileCopyrightText: 2020 Andrey Butirsky <butirsky@gmail.com>
    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#pragma once

#include <QList>
#include <QObject>
#include <qqmlregistration.h>

#include "layoutnames.h"

namespace Sonic::Ipc {
class Client;
class Connection;
}

// The current keyboard layout and the configured layouts, from the keyboard daemon over Sonic IPC
class KeyboardLayout : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(uint layout MEMBER mLayout WRITE setLayout NOTIFY layoutChanged)

    Q_PROPERTY(const QList<LayoutNames> &layoutsList READ getLayoutsList NOTIFY layoutsListChanged)

public:
    explicit KeyboardLayout(QObject *parent = nullptr);
    ~KeyboardLayout() override;

Q_SIGNALS:
    void layoutChanged();
    void layoutsListChanged();

protected:
    Q_INVOKABLE void switchToNextLayout();
    Q_INVOKABLE void switchToPreviousLayout();

private:
    void setLayout(uint index);
    const QList<LayoutNames> &getLayoutsList() const
    {
        return mLayoutsList;
    }

    void onConnected(Sonic::Ipc::Connection *connection);
    void handleFrame(quint32 type, const QByteArray &payload);
    void send(qint32 message, const QByteArray &payload = {});

    uint mLayout = 0;
    QList<LayoutNames> mLayoutsList;
    Sonic::Ipc::Client *mClient = nullptr;
    Sonic::Ipc::Connection *mConnection = nullptr;
};
