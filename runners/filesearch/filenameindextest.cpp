/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filenameindex.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class FileNameIndexTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testRanking();
    void testHiddenAndSkippedFolders();
    void testDepthLimit();
    void testEntryLimit();
    void testResultLimit();

private:
    void touch(const QString &relativePath);
    QStringList names(const QList<FileNameIndex::Result> &results) const;

    QTemporaryDir m_root;
};

void FileNameIndexTest::touch(const QString &relativePath)
{
    const QString path = m_root.filePath(relativePath);
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
}

QStringList FileNameIndexTest::names(const QList<FileNameIndex::Result> &results) const
{
    QStringList list;
    for (const FileNameIndex::Result &result : results) {
        list << QDir(m_root.path()).relativeFilePath(result.entry.path);
    }
    return list;
}

void FileNameIndexTest::initTestCase()
{
    QVERIFY(m_root.isValid());
    touch(QStringLiteral("notes/budget plan.txt"));
    touch(QStringLiteral("notes/Plan.odt"));
    touch(QStringLiteral("plans/old/planning.md"));
    touch(QStringLiteral(".hidden/plan.txt"));
    touch(QStringLiteral(".plan"));
    touch(QStringLiteral("code/node_modules/plan.js"));
    touch(QStringLiteral("a/b/c/d/deep-plan.txt"));
}

void FileNameIndexTest::testRanking()
{
    FileNameIndex index(m_root.path(), {.maxDepth = 8, .maxEntries = 1000, .walkBudgetMs = 5000});
    const QList<FileNameIndex::Result> results = index.search(QStringLiteral("plan"), 50);
    QVERIFY(index.isComplete());
    const QStringList found = names(results);
    // Exact (name without extension), then prefixes, then other matches; case-insensitive.
    QCOMPARE(found.first(), QStringLiteral("notes/Plan.odt"));
    QCOMPARE(results.first().kind, FileNameIndex::Kind::Exact);
    QVERIFY(found.contains(QStringLiteral("plans")));
    QVERIFY(found.contains(QStringLiteral("plans/old/planning.md")));
    QVERIFY(found.contains(QStringLiteral("notes/budget plan.txt")));
    QCOMPARE(results.last().kind, FileNameIndex::Kind::Contains);
}

void FileNameIndexTest::testHiddenAndSkippedFolders()
{
    FileNameIndex index(m_root.path(), {.maxDepth = 8, .maxEntries = 1000, .walkBudgetMs = 5000});
    const QStringList found = names(index.search(QStringLiteral("plan"), 50));
    QVERIFY(!found.contains(QStringLiteral(".hidden/plan.txt")));
    QVERIFY(!found.contains(QStringLiteral(".plan")));
    QVERIFY(!found.contains(QStringLiteral("code/node_modules/plan.js")));
}

void FileNameIndexTest::testDepthLimit()
{
    FileNameIndex shallow(m_root.path(), {.maxDepth = 2, .maxEntries = 1000, .walkBudgetMs = 5000});
    QVERIFY(!names(shallow.search(QStringLiteral("deep-plan"), 50)).contains(QStringLiteral("a/b/c/d/deep-plan.txt")));
    FileNameIndex deep(m_root.path(), {.maxDepth = 8, .maxEntries = 1000, .walkBudgetMs = 5000});
    QVERIFY(names(deep.search(QStringLiteral("deep-plan"), 50)).contains(QStringLiteral("a/b/c/d/deep-plan.txt")));
}

void FileNameIndexTest::testEntryLimit()
{
    FileNameIndex index(m_root.path(), {.maxDepth = 8, .maxEntries = 3, .walkBudgetMs = 5000});
    index.search(QStringLiteral("plan"), 50);
    QCOMPARE(index.size(), 3);
    QVERIFY(index.isComplete());
}

void FileNameIndexTest::testResultLimit()
{
    FileNameIndex index(m_root.path(), {.maxDepth = 8, .maxEntries = 1000, .walkBudgetMs = 5000});
    QCOMPARE(index.search(QStringLiteral("plan"), 2).size(), 2);
}

QTEST_GUILESS_MAIN(FileNameIndexTest)

#include "filenameindextest.moc"
