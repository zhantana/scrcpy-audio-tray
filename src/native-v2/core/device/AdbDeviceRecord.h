#pragma once

#include "DeviceIdentity.h"

#include <QList>
#include <QMap>
#include <QString>

struct AdbDeviceRecord {
    DeviceIdentity identity;
    QString state;
    QMap<QString, QString> metadata;
    QString source;
    QString rawLine;
};

struct AdbMdnsServiceRecord {
    DeviceIdentity identity;
    QString serviceInstance;
    QString serviceType;
    QString endpoint;
    QString rawLine;
};

struct AdbParseDiagnostic {
    int lineNumber = 0;
    QString message;
    QString rawLine;
};

struct AdbDevicesParseResult {
    QList<AdbDeviceRecord> devices;
    QList<AdbParseDiagnostic> diagnostics;
};

struct AdbMdnsParseResult {
    QList<AdbMdnsServiceRecord> services;
    QList<AdbParseDiagnostic> diagnostics;
};
