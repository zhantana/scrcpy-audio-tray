#pragma once

#include <QByteArray>
#include <QString>
#include <QProcess>

struct AdbResult {
    bool started = false;
    bool timedOut = false;
    bool cancelled = false;
    bool outputTruncated = false;
    // True only when the Windows process was assigned to its Job Object before resume.
    // Portable fallback backends do not claim process-tree containment.
    bool processTreeContained = false;
    // True when the command explicitly permits persistent descendants to outlive it.
    bool persistentChildrenMayOutlive = false;
    int exitCode = -1;
    QProcess::ExitStatus exitStatus = QProcess::CrashExit;
    qint64 elapsedMs = 0;
    QByteArray standardOutput;
    QByteArray standardError;
    QString errorString;

    [[nodiscard]] bool succeeded() const {
        return started && !timedOut && !cancelled
            && exitStatus == QProcess::NormalExit && exitCode == 0;
    }
};
