#pragma once

#include "AdbBinaryInfo.h"
#include "AdbDeviceRecord.h"
#include "AdbRunner.h"

class AdbClient final {
public:
    explicit AdbClient(AdbBinaryInfo binary, AdbRunner runner = {});

    [[nodiscard]] bool isReady() const;
    [[nodiscard]] QString errorString() const;
    [[nodiscard]] const AdbBinaryInfo &binaryInfo() const;

    [[nodiscard]] AdbResult version() const;
    [[nodiscard]] AdbResult devices() const;
    [[nodiscard]] AdbResult mdnsServices() const;
    [[nodiscard]] AdbResult startServer() const;
    [[nodiscard]] AdbResult connect(const QString &endpoint) const;
    [[nodiscard]] AdbResult pair(const QString &endpoint, const QString &pairingCode) const;
    [[nodiscard]] AdbResult disconnect(const QString &endpoint) const;
    [[nodiscard]] AdbResult getState(const QString &serial) const;

    [[nodiscard]] static AdbBinaryInfo probe(
        const QString &executablePath, const AdbRunner &runner = {});

    [[nodiscard]] static bool isValidEndpoint(const QString &endpoint);
    [[nodiscard]] static bool isValidPairingCode(const QString &pairingCode);
    [[nodiscard]] static bool isValidSerial(const QString &serial);

private:
    [[nodiscard]] AdbResult run(const QStringList &arguments) const;
    [[nodiscard]] static AdbResult validationFailure(const QString &message);

    AdbBinaryInfo m_binary;
    AdbRunner m_runner;
    QString m_error;
};
