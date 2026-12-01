/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QQueue>
#include <QString>

/*
 * The names of the files and folders below a root folder, kept in memory while the user types.
 * The walk continues across searches within a time budget, so the first keystrokes answer quickly
 * and later ones see more; nothing is written to disk.
 */
class FileNameIndex {
public:
    struct Limits {
        int maxDepth = 8;
        int maxEntries = 300000;
        int walkBudgetMs = 300;
    };

    struct Entry {
        QString path;
        QString name;
        bool isDir = false;
    };

    enum class Kind {
        Exact, // the whole name, or the name without its extension
        Prefix,
        Contains,
    };

    struct Result {
        Entry entry;
        Kind kind;
    };

    explicit FileNameIndex(const QString &root);
    FileNameIndex(const QString &root, Limits limits);

    /*
     * Walks on for up to the time budget, then returns at most maxResults entries whose name contains
     * term, case-insensitively: exact names first, then prefixes, then other matches.
     */
    QList<Result> search(const QString &term, int maxResults);

    /* Whether the whole tree, within the limits, has been walked. */
    bool isComplete() const;
    qsizetype size() const;
    /* Milliseconds since the walk started. */
    qint64 age() const;

private:
    struct PendingDir {
        QString path;
        int depth;
    };

    void walk(int budgetMs);

    QString m_root;
    Limits m_limits;
    QList<Entry> m_entries;
    QQueue<PendingDir> m_pending;
    QElapsedTimer m_age;
};
