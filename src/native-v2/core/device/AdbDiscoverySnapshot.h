#pragma once

#include "AdbBinaryInfo.h"
#include "AdbDeviceRecord.h"

#include <QDateTime>
#include <QMetaType>
#include <QStringList>

#include <QtGlobal>

enum class AdbDiscoveryState {
    Idle,
    Discovering,
    Ready,
    Error,
    Cancelled,
};

struct AdbDiscoverySnapshot {
    quint64 generation = 0;
    AdbDiscoveryState state = AdbDiscoveryState::Idle;
    QDateTime completedAt;
    AdbBinaryInfo binary;
    QList<AdbDeviceRecord> devices;
    QList<AdbMdnsServiceRecord> mdnsServices;
    QString error;
    QStringList diagnostics;
    bool deviceListSucceeded = false;
    bool mdnsQuerySucceeded = false;
};

Q_DECLARE_METATYPE(AdbDiscoverySnapshot)
