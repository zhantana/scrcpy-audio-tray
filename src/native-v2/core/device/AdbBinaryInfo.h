#pragma once

#include <QString>

struct AdbBinaryInfo {
    QString executablePath;
    QString source;
    QString protocolVersion;
    QString platformToolsVersion;
    QString rawVersionOutput;
    bool validated = false;
    QString validationError;
};
