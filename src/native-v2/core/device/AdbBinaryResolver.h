#pragma once

#include "AdbBinaryInfo.h"
#include "AdbRunner.h"

#include <QList>
#include <QProcessEnvironment>

#include <atomic>

struct AdbBinaryCandidate {
    QString path;
    QString source;
};

struct AdbBinaryResolution {
    AdbBinaryInfo binary;
    QList<QString> diagnostics;

    [[nodiscard]] bool found() const { return binary.validated; }
};

class AdbBinaryResolver final {
public:
    [[nodiscard]] static QList<AdbBinaryCandidate> buildCandidates(
        const QString &configuredPath,
        const QProcessEnvironment &environment,
        const QString &pathCandidate = {});

    [[nodiscard]] static AdbBinaryResolution resolve(
        const QString &configuredPath = {},
        const QProcessEnvironment &environment = QProcessEnvironment::systemEnvironment(),
        const QString &pathCandidate = {},
        const AdbRunner &runner = {},
        const std::atomic_bool *cancellation = nullptr);
};
