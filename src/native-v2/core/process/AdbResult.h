#pragma once

#include <QByteArray>
#include <QString>
#include <QProcess>

struct AdbResult {
    bool started = false;
    bool timedOut = false;
    bool cancelled = false;
    bool outputTruncated = false;
    bool processTreeContained = false;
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
