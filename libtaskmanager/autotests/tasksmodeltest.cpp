/*
    SPDX-FileCopyrightText: 2022 Fushan Wen <qydwhotmail@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include <QQmlApplicationEngine>
#include <QSignalSpy>
#include <QTest>

#include <Sonic/Logging/Log>

#include "abstracttasksmodel.h" // For enums
#include "taskfilterproxymodel.h"
#include "tasksmodel.h"

using namespace Qt::StringLiterals;
using namespace TaskManager;

class TestAbstractTasksModel : public AbstractTasksModel {
public:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : m_rowCount;
    }

    void setRowCount(int rowCount)
    {
        beginResetModel();
        m_rowCount = rowCount;
        endResetModel();
    }

private:
    int m_rowCount = 0;
};

class TasksModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void test_roleNamesAvoidFinalQmlMembers();
    void test_filterRepeatedSourceAssignment_data();
    void test_filterRepeatedSourceAssignment();
    void test_filterSourceReplacement();

    /**
     * Test moving a launcher in the 'Task Manager' with "Keep launchers separate",
     * "Group by program name", "Launch in place"  and Manual sorting
     * @see https://bugs.kde.org/472524
     */
    void test_moveLauncherBug472524();

    /**
     * Task manager open entries jump around when pinned apps are moved
     * in the 'Task Manager' with "Keep launchers separate" option
     * unchecked
     * @see https://bugs.kde.org/444816
     */
    void test_moveBug444816();

    /**
     * Pinned apps with a preferred://[something] URI that resolves to nothing should be hidden
     *
     * @see https://bugs.kde.org/436667
     */
    void test_filterOutInvalidPreferredLaunchers();
};

void TasksModelTest::initTestCase()
{
    QGuiApplication::setQuitOnLastWindowClosed(false);
}

void TasksModelTest::test_roleNamesAvoidFinalQmlMembers()
{
    TestAbstractTasksModel model;
    QCOMPARE(model.roleNames().value(AbstractTasksModel::StackingOrder), QByteArrayLiteral("stackingOrder"));
}

void TasksModelTest::test_filterRepeatedSourceAssignment_data()
{
    QTest::addColumn<int>("assignmentCount");
    QTest::newRow("once") << 1;
    QTest::newRow("twice") << 2;
    QTest::newRow("five-times") << 5;
}

void TasksModelTest::test_filterRepeatedSourceAssignment()
{
    QFETCH(int, assignmentCount);

    TestAbstractTasksModel source;
    source.setRowCount(2);
    TaskFilterProxyModel proxy;
    for (int i = 0; i < assignmentCount; ++i) {
        proxy.setSourceModel(&source);
    }
    QCOMPARE(proxy.rowCount(), 2);

    QSignalSpy resetSpy(&proxy, &QAbstractItemModel::modelReset);
    QVERIFY(resetSpy.isValid());
    source.setRowCount(0);
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(proxy.rowCount(), 0);

    source.setRowCount(3);
    QCOMPARE(resetSpy.count(), 2);
    QCOMPARE(proxy.rowCount(), 3);
}

void TasksModelTest::test_filterSourceReplacement()
{
    TestAbstractTasksModel first;
    first.setRowCount(2);
    TestAbstractTasksModel second;
    second.setRowCount(3);
    TaskFilterProxyModel proxy;
    proxy.setSourceModel(&first);
    proxy.setSourceModel(&second);
    proxy.setSourceModel(&second);
    QCOMPARE(proxy.rowCount(), 3);

    QSignalSpy resetSpy(&proxy, &QAbstractItemModel::modelReset);
    first.setRowCount(4);
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(proxy.rowCount(), 3);
    second.setRowCount(1);
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(proxy.rowCount(), 1);

    proxy.setSourceModel(nullptr);
    proxy.setSourceModel(nullptr);
    resetSpy.clear();
    second.setRowCount(5);
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(proxy.rowCount(), 0);

    proxy.setSourceModel(&first);
    QCOMPARE(proxy.rowCount(), 4);
    resetSpy.clear();
    first.setRowCount(0);
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(proxy.rowCount(), 0);
}

void TasksModelTest::test_moveLauncherBug472524()
{
    // Prepare two launchers and swap them
    TasksModel model;

    // Follow required settings in BUG 472524
    model.setSeparateLaunchers(true);
    model.setGroupMode(TasksModel::GroupApplications);
    model.setLaunchInPlace(true);
    model.setSortMode(TasksModel::SortManual);

    QSignalSpy rowInsertedSpy(&model, &TasksModel::rowsInserted);

    int rowCount = model.rowCount();
    QVERIFY(model.launcherList().empty());
    const QUrl launcherUrl = QUrl::fromLocalFile(QFINDTESTDATA("data/applications/GammaRay.desktop"));
    const QUrl launcherUrl2 = QUrl::fromLocalFile(QFINDTESTDATA("data/applications/org.kde.gwenview_importer.desktop"));
    model.setLauncherList(QStringList{launcherUrl.toString(), launcherUrl2.toString()});

    // Both launchers are added as expected
    QCOMPARE(model.launcherList().size(), 2);
    QCOMPARE(model.rowCount(), rowCount + 2);

    // The launchers are in the expected positions
    QCOMPARE(model.index(0, 0).data(Qt::DisplayRole).toString(), QStringLiteral("GammaRay"));
    QCOMPARE(model.index(1, 0).data(Qt::DisplayRole).toString(), QStringLiteral("Gwenview Importer"));

    // Swap the first and second launcher
    QVERIFY(model.move(0, 1));
    QCoreApplication::processEvents();

    // The launchers are swapped
    QCOMPARE(model.index(0, 0).data(Qt::DisplayRole).toString(), QStringLiteral("Gwenview Importer"));
    QCOMPARE(model.index(1, 0).data(Qt::DisplayRole).toString(), QStringLiteral("GammaRay"));
}

void TasksModelTest::test_moveBug444816()
{
    // Prepare launchers and running tasks
    TasksModel model;

    // Follow required settings in BUG 444816
    model.setGroupMode(TasksModel::GroupDisabled);
    model.setSeparateLaunchers(false);
    model.setSortMode(TasksModel::SortManual);

    QSignalSpy rowInsertedSpy(&model, &TasksModel::rowsInserted);

    int rowCount = model.rowCount();
    QVERIFY(model.launcherList().empty());
    const QUrl launcherUrl = QUrl::fromLocalFile(QFINDTESTDATA("data/applications/GammaRay.desktop"));
    model.setLauncherList(QStringList{launcherUrl.toString()});
    // A launcher is added as expected
    QCOMPARE(model.launcherList().size(), 1);
    QCOMPARE(++rowCount, model.rowCount());

    // Create two new windows
    QVariantMap firstWindowProperties;
    firstWindowProperties.insert(QStringLiteral("title"), QStringLiteral("__testwindow__firstwindow__"));
    QVariantMap secondWindowProperties;
    secondWindowProperties.insert(QStringLiteral("title"), QStringLiteral("__testwindow__secondwindow__"));
    QVariantMap initialProperties;
    initialProperties.insert(QStringLiteral("windowInitialProperties"), QVariantList{firstWindowProperties, secondWindowProperties});

    QQmlApplicationEngine engine;
    engine.setInitialProperties(initialProperties);
    const QString qmlFileName = QFINDTESTDATA("data/windows/ManyWindows.qml");
    engine.load(qmlFileName);

    // Make sure two new windows have been created
    for (int i = 0; i < initialProperties[QStringLiteral("windowInitialProperties")].toList().size(); ++i) {
        rowInsertedSpy.wait(1000);
    }
    QCOMPARE(++ ++rowCount, model.rowCount());

    // TasksModel now looks like: [Launcher] [...] [__testwindow__firstwindow__] [__testwindow__secondwindow__]
    // This test tries to move [Launcher] to the position between the two tasks
    int launcherRow = -1;
    for (int i = 0; i < model.rowCount(); ++i) {
        if (model.index(i, 0).data(AbstractTasksModel::IsLauncher).toBool()) {
            launcherRow = i;
            break;
        }
    }
    QVERIFY(launcherRow >= 0);

    int firstWindowRow = -1;
    for (int i = 0; i < model.rowCount(); ++i) {
        if (model.index(i, 0).data(Qt::DisplayRole).toString() == firstWindowProperties[QStringLiteral("title")]) {
            firstWindowRow = i;
            break;
        }
    }
    QVERIFY(firstWindowRow >= 0);

    sonicDebug() << "********* BEGIN Before *********";
    for (int i = 0; i < model.rowCount(); ++i) {
        sonicDebug() << i << model.index(i, 0).data(Qt::DisplayRole).toString();
    }
    sonicDebug() << "********* End Before *********";

    QVERIFY(model.move(launcherRow, firstWindowRow));
    QCoreApplication::processEvents();

    // Verify the order
    for (int i = 0; i < model.rowCount(); ++i) {
        if (model.index(i, 0).data(AbstractTasksModel::IsLauncher).toBool()) {
            launcherRow = i;
            break;
        }
    }
    for (int i = 0; i < model.rowCount(); ++i) {
        if (model.index(i, 0).data(Qt::DisplayRole).toString() == firstWindowProperties[QStringLiteral("title")]) {
            firstWindowRow = i;
            break;
        }
    }

    sonicDebug() << "********* BEGIN After *********";
    for (int i = 0; i < model.rowCount(); ++i) {
        sonicDebug() << i << model.index(i, 0).data(Qt::DisplayRole).toString();
    }
    sonicDebug() << "********* END After *********";

    QCOMPARE(firstWindowRow + 1, launcherRow);
}

void TasksModelTest::test_filterOutInvalidPreferredLaunchers()
{
    // Prepare launchers and running tasks
    TasksModel model;

    model.setLauncherList(QStringList{
        u"preferred://nonexistent"_s,
    });
    QCOMPARE(model.launcherList().size(), 0);

    const QUrl launcherUrl = QUrl::fromLocalFile(QFINDTESTDATA("data/applications/GammaRay.desktop"));
    model.setLauncherList(QStringList{
        u"preferred://nonexistent"_s,
        launcherUrl.toString(),
    });
    QCOMPARE(model.launcherList().size(), 1);
}

QTEST_MAIN(TasksModelTest)

#include "tasksmodeltest.moc"
