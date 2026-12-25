/*
 SPDX-FileCopyrightText: 2023 David Edmundson <davidedmundson@kde.org>
 SPDX-FileCopyrightText: 2023 David Redondo <kde@david-redondo.de>

SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include <chrono>

#include <QEventLoop>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QThreadPool>
#include <QTimer>
#include <cstdlib>

#include <qpa/qplatformnativeinterface.h>

#include <abstracttasksmodel.h>
#include <windowtasksmodel.h>

#include <KConfigGroup>
#include <KSharedConfig>

#include <Sonic/Logging/Log>
#include <Sonic/Logging/Logging>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.fallback-session-save")

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    Sonic::Logging::install();
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    QGuiApplication::setDesktopFileName(u"plasma-fallback-session-save"_s);
    QGuiApplication a(argc, argv);
    a.setApplicationName(u"plasmasessionrestore"_s);

    a.setDesktopSettingsAware(false);

    TaskManager::WindowTasksModel tasksModel(&a);

    KSharedConfig::Ptr config = KSharedConfig::openStateConfig();

    const QStringList groupList = config->groupList();
    for (const QString &group : groupList) {
        config->deleteGroup(group);
    }

    QSet<QString> seenAppIds;
    for (int i = 0; i < tasksModel.rowCount(); ++i) {
        const QModelIndex index = tasksModel.index(i, 0);
        QString appId = tasksModel.data(index, TaskManager::AbstractTasksModel::AppId).toString();

        if (seenAppIds.contains(appId)) {
            sonicDebug() << "Skipping duplicate" << appId;
            continue;
        }

        static const auto excludeApps = []() -> QStringList {
            KSharedConfig::Ptr config = KSharedConfig::openConfig(u"ksmserverrc"_s);
            KConfigGroup generalGroup(config, u"General"_s);
            return generalGroup.readEntry("excludeApps").split(QRegularExpression(u"[,:]"_s), Qt::SkipEmptyParts);
        }();
        if (excludeApps.contains(appId)) {
            sonicDebug() << "Excluding" << appId;
            continue;
        }

        auto group = config->group(QString::number(i));
        sonicDebug() << "Saving" << group.name() << appId;
        group.writeEntry("appId", appId);
        seenAppIds.insert(appId);
    }

    config->sync();

    return EXIT_SUCCESS;
}
