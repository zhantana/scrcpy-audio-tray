#include "AdbBinaryResolver.h"

#include "AdbClient.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QSet>
#include <utility>

namespace {
QString adbExecutableName() {
#if defined(Q_OS_WIN)
    return QStringLiteral("adb.exe");
#else
    return QStringLiteral("adb");
#endif
}

QString sdkCandidate(const QString &root) {
    if (root.trimmed().isEmpty()) return {};
    return QDir(root).filePath(QStringLiteral("platform-tools/") + adbExecutableName());
}

QString normalizedPath(const QString &path) {
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

QString pathKey(const QString &path) {
    const QString normalized = normalizedPath(path);
#if defined(Q_OS_WIN)
    return normalized.toCaseFolded();
#else
    return normalized;
#endif
}
}

QList<AdbBinaryCandidate> AdbBinaryResolver::buildCandidates(
    const QString &configuredPath,
    const QProcessEnvironment &environment,
    const QString &pathCandidate) {
    QList<AdbBinaryCandidate> candidates;
    QSet<QString> seen;

    const auto add = [&candidates, &seen](const QString &path, const QString &source) {
        if (path.trimmed().isEmpty()) return;
        const QString normalized = normalizedPath(path);
        const QString key = pathKey(normalized);
        if (seen.contains(key)) return;
        seen.insert(key);
        candidates.push_back({normalized, source});
    };

    add(configuredPath, QStringLiteral("configured"));
    add(sdkCandidate(environment.value(QStringLiteral("ANDROID_SDK_ROOT"))),
        QStringLiteral("ANDROID_SDK_ROOT"));
    add(sdkCandidate(environment.value(QStringLiteral("ANDROID_HOME"))),
        QStringLiteral("ANDROID_HOME"));
#if defined(Q_OS_WIN)
    const QString localAppData = environment.value(QStringLiteral("LOCALAPPDATA"));
    if (!localAppData.isEmpty()) {
        add(sdkCandidate(QDir(localAppData).filePath(QStringLiteral("Android/Sdk"))),
            QStringLiteral("LOCALAPPDATA"));
    }
#endif
    add(pathCandidate, QStringLiteral("PATH"));
    return candidates;
}

AdbBinaryResolution AdbBinaryResolver::resolve(
    const QString &configuredPath,
    const QProcessEnvironment &environment,
    const QString &pathCandidate,
    const AdbRunner &runner,
    const std::atomic_bool *cancellation) {
    QString resolvedPathCandidate = pathCandidate;
    if (resolvedPathCandidate.isEmpty()) {
        resolvedPathCandidate = QStandardPaths::findExecutable(adbExecutableName());
    }

    AdbBinaryResolution resolution;
    const QList<AdbBinaryCandidate> candidates =
        buildCandidates(configuredPath, environment, resolvedPathCandidate);

    for (const AdbBinaryCandidate &candidate : candidates) {
        if (cancellation && cancellation->load(std::memory_order_relaxed)) {
            resolution.binary.validationError = QStringLiteral("ADB resolution cancelled");
            return resolution;
        }
        AdbBinaryInfo info = AdbClient::probe(candidate.path, runner, cancellation);
        if (info.validated) {
            info.source = candidate.source;
            resolution.binary = std::move(info);
            return resolution;
        }

        resolution.diagnostics.push_back(
            QStringLiteral("%1 (%2): %3")
                .arg(candidate.source, candidate.path, info.validationError));
    }

    if (candidates.isEmpty()) {
        resolution.binary.validationError =
            QStringLiteral("No ADB candidates were found in configuration, Android SDK variables or PATH");
    } else {
        resolution.binary.validationError =
            QStringLiteral("No valid ADB executable was found; inspect candidate diagnostics");
    }
    return resolution;
}
