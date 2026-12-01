/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "filenameindex.h"

#include <KRunner/IpcRunnerService>

#include <QTimer>

#include <memory>
#include <optional>

/*
 * Finds files and folders below the home folder by name, without an index on disk: from the
 * system's locate database when it is fresh, otherwise from an in-memory name list kept while the
 * user types. Runs as the Sonic IPC service org.sonicde.runners.filesearch.
 */
class FileSearchRunner : public KRunner::IpcRunnerService {
public:
    explicit FileSearchRunner(const QString &home);

    QList<Match> match(const QString &query) override;
    void run(const QString &matchId, const QString &actionId, const QString &activationToken) override;
    KRunner::Actions actions() override;
    void teardown() override;

    /* At most this many results per category, as the indexed search had. */
    static constexpr int MaxPerCategory = 10;

private:
    std::optional<QList<FileNameIndex::Result>> searchLocate(const QString &term, int maxResults) const;
    QList<FileNameIndex::Result> search(const QString &term, int maxResults);
    void stayAlive();

    QString m_home;
    std::unique_ptr<FileNameIndex> m_index;
    QTimer m_idleTimer;
};
