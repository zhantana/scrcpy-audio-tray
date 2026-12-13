#pragma once

#include <QDateTime>
#include <QMetaType>
#include <QString>

#include <QtGlobal>

enum class AdbWirelessOperationKind {
    Pair,
    Connect,
};

enum class AdbWirelessOperationState {
    Succeeded,
    Failed,
    Cancelled,
};

struct AdbWirelessOperationResult {
    quint64 generation = 0;
    AdbWirelessOperationKind kind = AdbWirelessOperationKind::Pair;
    AdbWirelessOperationState state = AdbWirelessOperationState::Failed;
    QString message;
    QDateTime completedAt;
};

Q_DECLARE_METATYPE(AdbWirelessOperationResult)
