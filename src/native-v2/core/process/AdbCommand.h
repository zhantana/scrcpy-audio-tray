#pragma once

#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

enum class ProcessTreePolicy {
    TerminateTree,
    PreservePersistentChildren,
};

struct AdbCommand {
    QString executablePath;
    QStringList arguments;
    QString workingDirectory;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    ProcessTreePolicy processTreePolicy = ProcessTreePolicy::TerminateTree;
    int startupTimeoutMs = 5000;
    int timeoutMs = 30000;
    qsizetype maxStdoutBytes = 1024 * 1024;
    qsizetype maxStderrBytes = 256 * 1024;
};
