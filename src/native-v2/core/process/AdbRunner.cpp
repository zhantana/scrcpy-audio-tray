#include "AdbRunner.h"
#include "WindowsProcessRunner.h"

#if !defined(Q_OS_WIN)
#include <QElapsedTimer>
#include <QProcess>
#include <algorithm>

namespace {
void appendBounded(QByteArray &destination, const QByteArray &chunk,
                   qsizetype limit, bool &truncated) {
    if (chunk.isEmpty()) return;
    const qsizetype available = std::max<qsizetype>(0, limit - destination.size());
    const qsizetype accepted = std::min(available, chunk.size());
    if (accepted > 0) destination.append(chunk.constData(), accepted);
    if (accepted < chunk.size()) truncated = true;
}
}
#endif

AdbResult AdbRunner::run(const AdbCommand &command,
                         const std::atomic_bool *cancellation) const {
#if defined(Q_OS_WIN)
    return WindowsProcessRunner::run(command, cancellation);
#else
AdbResult AdbRunner::run(const AdbCommand &command,
                         const std::atomic_bool *cancellation) const {
    AdbResult result;
    QElapsedTimer elapsed;
    elapsed.start();

    if (command.executablePath.trimmed().isEmpty()) {
        result.errorString = QStringLiteral("Executable path is empty");
        return result;
    }
    if (command.startupTimeoutMs <= 0 || command.timeoutMs <= 0
        || command.maxStdoutBytes < 0 || command.maxStderrBytes < 0) {
        result.errorString = QStringLiteral("Invalid timeout or output limit");
        return result;
    }

    QProcess process;
    process.setProgram(command.executablePath);
    process.setArguments(command.arguments);
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.setProcessEnvironment(command.environment);
    if (!command.workingDirectory.isEmpty()) {
        process.setWorkingDirectory(command.workingDirectory);
    }

    process.start();
    if (!process.waitForStarted(command.startupTimeoutMs)) {
        result.errorString = process.errorString();
        result.elapsedMs = elapsed.elapsed();
        return result;
    }
    result.started = true;

    WindowsJob job;
    result.processTreeContained = job.attach(process.processId());

    const qint64 runStartedAt = elapsed.elapsed();
    bool terminationRequested = false;

    while (process.state() != QProcess::NotRunning) {
        const QByteArray out = process.readAllStandardOutput();
        const QByteArray err = process.readAllStandardError();
        appendBounded(result.standardOutput, out, command.maxStdoutBytes,
                      result.outputTruncated);
        appendBounded(result.standardError, err, command.maxStderrBytes,
                      result.outputTruncated);

        if (!terminationRequested && cancellation != nullptr
            && cancellation->load(std::memory_order_relaxed)) {
            result.cancelled = true;
            terminationRequested = true;
        }
        if (!terminationRequested && elapsed.elapsed() - runStartedAt >= command.timeoutMs) {
            result.timedOut = true;
            terminationRequested = true;
        }

        if (terminationRequested) {
            if (result.processTreeContained) {
                job.terminate();
            }
            process.kill();
            process.waitForFinished(1000);
            break;
        }

        process.waitForReadyRead(10);
    }

    appendBounded(result.standardOutput, process.readAllStandardOutput(),
                  command.maxStdoutBytes, result.outputTruncated);
    appendBounded(result.standardError, process.readAllStandardError(),
                  command.maxStderrBytes, result.outputTruncated);

    if (process.state() != QProcess::NotRunning) {
        process.kill();
        process.waitForFinished(1000);
    }

    result.exitCode = process.exitCode();
    result.exitStatus = process.exitStatus();
    if (process.error() != QProcess::UnknownError
        && result.errorString.isEmpty()
        && process.exitStatus() == QProcess::CrashExit) {
        result.errorString = process.errorString();
    }
    result.elapsedMs = elapsed.elapsed();
    return result;
}
#endif
}
