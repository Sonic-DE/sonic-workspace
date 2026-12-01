/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filenameindex.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

namespace {
// Folders that hold many files nobody searches for by name; hidden folders are skipped anyway.
bool isSkippedFolder(const QString &name)
{
    static const QSet<QString> skipped{QStringLiteral("node_modules"), QStringLiteral("__pycache__"), QStringLiteral("CMakeFiles")};
    return skipped.contains(name);
}

QString baseName(const QString &name)
{
    const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? name.left(dot) : name;
}
}

FileNameIndex::FileNameIndex(const QString &root)
    : FileNameIndex(root, Limits())
{
}

FileNameIndex::FileNameIndex(const QString &root, Limits limits)
    : m_root(root)
    , m_limits(limits)
{
    m_pending.enqueue({root, 0});
    m_age.start();
}

void FileNameIndex::walk(int budgetMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!m_pending.isEmpty() && m_entries.size() < m_limits.maxEntries && timer.elapsed() < budgetMs) {
        const PendingDir dir = m_pending.dequeue();
        // Hidden entries are left out: QDir::Hidden isn't requested.
        QDirIterator it(dir.path, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
        while (it.hasNext() && m_entries.size() < m_limits.maxEntries) {
            it.next();
            const QFileInfo info = it.fileInfo();
            const QString name = info.fileName();
            const bool isDir = info.isDir();
            if (isDir && isSkippedFolder(name)) {
                continue;
            }
            m_entries.append({info.filePath(), name, isDir});
            // Symlinked folders are listed but not entered, so a link loop can't run on.
            if (isDir && !info.isSymLink() && dir.depth + 1 < m_limits.maxDepth) {
                m_pending.enqueue({info.filePath(), dir.depth + 1});
            }
        }
    }
}

QList<FileNameIndex::Result> FileNameIndex::search(const QString &term, int maxResults)
{
    walk(m_limits.walkBudgetMs);

    QList<Result> exact;
    QList<Result> prefix;
    QList<Result> contains;
    for (const Entry &entry : std::as_const(m_entries)) {
        if (!entry.name.contains(term, Qt::CaseInsensitive)) {
            continue;
        }
        if (entry.name.compare(term, Qt::CaseInsensitive) == 0 || baseName(entry.name).compare(term, Qt::CaseInsensitive) == 0) {
            exact.append({entry, Kind::Exact});
        } else if (entry.name.startsWith(term, Qt::CaseInsensitive)) {
            prefix.append({entry, Kind::Prefix});
        } else if (contains.size() < maxResults) {
            contains.append({entry, Kind::Contains});
        }
    }

    QList<Result> results = exact + prefix + contains;
    if (results.size() > maxResults) {
        results.resize(maxResults);
    }
    return results;
}

bool FileNameIndex::isComplete() const
{
    return m_pending.isEmpty() || m_entries.size() >= m_limits.maxEntries;
}

qsizetype FileNameIndex::size() const
{
    return m_entries.size();
}

qint64 FileNameIndex::age() const
{
    return m_age.elapsed();
}
