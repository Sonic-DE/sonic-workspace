/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filesearchrunner.h"

#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenFileManagerWindowJob>
#include <KIO/OpenUrlJob>
#include <KLocalizedString>
#include <KRunner/QueryMatch>
#include <KShell>

#include <Sonic/Logging/Log>

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QMimeDatabase>
#include <QProcess>
#include <QStandardPaths>

#include <cerrno>
#include <sys/stat.h>

using namespace std::chrono_literals;

namespace {
const QString s_openParentDirId = QStringLiteral("openParentDir");

// An in-memory name list is rebuilt after this long, so new files show up in later sessions.
constexpr qint64 MaxIndexAgeMs = 2 * 60 * 1000;
// The program exits when nobody has searched for this long; the next search starts it again.
constexpr auto IdleExit = 10min;
constexpr int MaxResults = 200;

QString baseName(const QString &name)
{
    const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? name.left(dot) : name;
}

FileNameIndex::Kind kindOf(const QString &name, const QString &term)
{
    if (name.compare(term, Qt::CaseInsensitive) == 0 || baseName(name).compare(term, Qt::CaseInsensitive) == 0) {
        return FileNameIndex::Kind::Exact;
    }
    return name.startsWith(term, Qt::CaseInsensitive) ? FileNameIndex::Kind::Prefix : FileNameIndex::Kind::Contains;
}

// The categories the indexed search used, by MIME type.
QString categoryFor(const QString &path, bool isDir, const QMimeDatabase &mimeDb)
{
    if (isDir) {
        return i18n("Folders");
    }
    const QMimeType mime = mimeDb.mimeTypeForFile(path, QMimeDatabase::MatchExtension);
    const QString name = mime.name();
    if (name.startsWith(QLatin1String("audio/"))) {
        return i18nc("Audio files; translate this as a plural noun in languages with a plural form of the word", "Audio");
    }
    if (name.startsWith(QLatin1String("image/"))) {
        return i18n("Images");
    }
    if (name.startsWith(QLatin1String("video/"))) {
        return i18n("Videos");
    }
    if (mime.inherits(QStringLiteral("application/vnd.oasis.opendocument.spreadsheet")) || name.contains(QLatin1String("spreadsheet"))
        || name.contains(QLatin1String("ms-excel")) || name == QLatin1String("text/csv")) {
        return i18n("Spreadsheets");
    }
    if (name.contains(QLatin1String("presentation")) || name.contains(QLatin1String("ms-powerpoint"))) {
        return i18n("Presentations");
    }
    if (name == QLatin1String("application/pdf") || name.contains(QLatin1String("opendocument.text")) || name.contains(QLatin1String("msword"))
        || name.contains(QLatin1String("wordprocessingml")) || name == QLatin1String("application/rtf") || name.contains(QLatin1String("epub"))) {
        return i18n("Documents");
    }
    if (mime.inherits(QStringLiteral("application/x-archive")) || mime.inherits(QStringLiteral("application/zip"))
        || mime.inherits(QStringLiteral("application/x-tar")) || mime.inherits(QStringLiteral("application/x-compressed-tar"))
        || name.contains(QLatin1String("x-7z")) || name.contains(QLatin1String("x-rar"))) {
        return i18n("Archives");
    }
    if (mime.inherits(QStringLiteral("text/plain"))) {
        return i18n("Texts");
    }
    return i18n("Files");
}

// plocate when its database was updated within two days. Other locates read their whole database on
// every query, which takes seconds. A database only plocate's group can read is trusted to be fresh.
QString usablePlocate()
{
    constexpr qint64 maxAge = 2 * 24 * 60 * 60;
    struct stat buf;
    if (stat("/var/lib/plocate/plocate.db", &buf) != 0) {
        if (errno != EACCES) {
            return {};
        }
    } else if (QDateTime::fromSecsSinceEpoch(buf.st_mtime).secsTo(QDateTime::currentDateTime()) > maxAge) {
        return {};
    }
    return QStandardPaths::findExecutable(QStringLiteral("plocate"));
}
}

FileSearchRunner::FileSearchRunner(const QString &home)
    : KRunner::IpcRunnerService(QStringLiteral("org.sonicde.runners.filesearch"))
    , m_home(QDir::cleanPath(home))
{
    m_idleTimer.setSingleShot(true);
    m_idleTimer.setInterval(IdleExit);
    connect(&m_idleTimer, &QTimer::timeout, qApp, &QCoreApplication::quit);
    m_idleTimer.start();
}

void FileSearchRunner::stayAlive()
{
    m_idleTimer.start();
}

std::optional<QList<FileNameIndex::Result>> FileSearchRunner::searchLocate(const QString &term, int maxResults) const
{
    static const QString program = usablePlocate();
    if (program.isEmpty()) {
        return std::nullopt;
    }
    QProcess process;
    // Ask for more than needed: results outside the home folder or in hidden folders are dropped below.
    process.start(program, {QStringLiteral("-0"), QStringLiteral("-i"), QStringLiteral("-l"), QString::number(maxResults * 10), QStringLiteral("--"), term});
    // Well inside the launcher's wait for a reply, so the name list can still answer.
    if (!process.waitForFinished(500) || process.exitStatus() != QProcess::NormalExit) {
        process.kill();
        sonicWarning() << program << "did not answer; using the name list";
        return std::nullopt;
    }
    const QString homePrefix = m_home + QLatin1Char('/');
    QList<FileNameIndex::Result> exact;
    QList<FileNameIndex::Result> prefix;
    QList<FileNameIndex::Result> contains;
    const QList<QByteArray> lines = process.readAllStandardOutput().split('\0');
    for (const QByteArray &line : lines) {
        const QString path = QFile::decodeName(line);
        if (!path.startsWith(homePrefix) || path.mid(homePrefix.size()).contains(QLatin1String("/."))
            || path.mid(homePrefix.size()).startsWith(QLatin1Char('.'))) {
            continue;
        }
        const QFileInfo info(path);
        const QString name = info.fileName();
        if (!name.contains(term, Qt::CaseInsensitive) || !info.exists()) {
            continue;
        }
        const FileNameIndex::Result result{{path, name, info.isDir()}, kindOf(name, term)};
        switch (result.kind) {
        case FileNameIndex::Kind::Exact:
            exact << result;
            break;
        case FileNameIndex::Kind::Prefix:
            prefix << result;
            break;
        case FileNameIndex::Kind::Contains:
            contains << result;
            break;
        }
    }
    QList<FileNameIndex::Result> results = exact + prefix + contains;
    if (results.size() > maxResults) {
        results.resize(maxResults);
    }
    return results;
}

QList<FileNameIndex::Result> FileSearchRunner::search(const QString &term, int maxResults)
{
    if (const auto located = searchLocate(term, maxResults)) {
        return *located;
    }
    if (!m_index || m_index->age() > MaxIndexAgeMs) {
        m_index = std::make_unique<FileNameIndex>(m_home);
    }
    return m_index->search(term, maxResults);
}

QList<FileSearchRunner::Match> FileSearchRunner::match(const QString &query)
{
    stayAlive();
    const QString term = query.trimmed();
    // Queries starting with '=' are for the calculator.
    if (term.size() < 2 || term.startsWith(QLatin1Char('='))) {
        return {};
    }

    const QMimeDatabase mimeDb;
    QHash<QString, int> perCategory;
    QList<Match> matches;
    // Below the application runner, as the indexed search did.
    qreal relevance = 0.75;
    const QList<FileNameIndex::Result> results = search(term, MaxResults);
    for (const FileNameIndex::Result &result : results) {
        const QString category = categoryFor(result.entry.path, result.entry.isDir, mimeDb);
        if (perCategory[category]++ >= MaxPerCategory) {
            continue;
        }
        Match match;
        const QUrl url = QUrl::fromLocalFile(result.entry.path);
        match.id = url.toString();
        match.text = result.entry.name;
        match.subtext = KShell::tildeCollapse(QFileInfo(result.entry.path).absolutePath());
        match.iconName = result.entry.isDir ? QStringLiteral("folder") : mimeDb.mimeTypeForFile(result.entry.path, QMimeDatabase::MatchExtension).iconName();
        match.category = category;
        match.urls = {url};
        match.categoryRelevance = qToUnderlying(result.kind == FileNameIndex::Kind::Exact        ? KRunner::QueryMatch::CategoryRelevance::Highest
                                                    : result.kind == FileNameIndex::Kind::Prefix ? KRunner::QueryMatch::CategoryRelevance::High
                                                                                                 : KRunner::QueryMatch::CategoryRelevance::Low);
        match.relevance = relevance;
        relevance = std::max(0.05, relevance - 0.01);
        matches << match;
    }
    return matches;
}

void FileSearchRunner::run(const QString &matchId, const QString &actionId, const QString &activationToken)
{
    stayAlive();
    const QUrl url(matchId);
    if (actionId == s_openParentDirId) {
        KIO::highlightInFileManager({url}, activationToken.toUtf8());
        return;
    }
    auto *job = new KIO::OpenUrlJob(url);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, QApplication::activeWindow()));
    job->setShowOpenOrExecuteDialog(true);
    job->setStartupId(activationToken.toUtf8());
    job->start();
}

KRunner::Actions FileSearchRunner::actions()
{
    return {KRunner::Action(s_openParentDirId, QStringLiteral("document-open-folder"), i18n("Open Containing Folder"))};
}

void FileSearchRunner::teardown()
{
    // The launcher closed: the next session reads the folders again.
    m_index.reset();
}
