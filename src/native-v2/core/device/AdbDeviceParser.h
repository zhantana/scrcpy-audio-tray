#pragma once

#include "AdbDeviceRecord.h"

#include <QByteArray>

class AdbDeviceParser final {
public:
    [[nodiscard]] static AdbDevicesParseResult parseDevices(const QByteArray &output);
    [[nodiscard]] static AdbMdnsParseResult parseMdnsServices(const QByteArray &output);
};
