#pragma once

#include "AdbBinaryInfo.h"
#include "AdbDeviceRecord.h"
#include "AdbRunner.h"

#include <atomic>

class AdbClient final {
public:
    explicit AdbClient(AdbBinaryInfo binary, AdbRunner runner = {});

    [[nodiscard]] bool isReady() const;
    [[nodiscard]] QString errorString() const;
    [[nodiscard]] const AdbBinaryInfo &binaryInfo() const;

    [[nodiscard]] AdbResult version(const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult devices(const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult mdnsServices(const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult startServer(const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult connect(const QString &endpoint, const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult pair(const QString &endpoint, const QString &pairingCode,
                                 const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult disconnect(const QString &endpoint, const std::atomic_bool *cancellation = nullptr) const;
    [[nodiscard]] AdbResult getState(const QString &serial, const std::atomic_bool *cancellation = nullptr) const;

    [[nodiscard]] static AdbBinaryInfo probe(
        const QString &executablePath, const AdbRunner &runner = {},
        const std::atomic_bool *cancellation = nullptr);

    [[nodiscard]] static bool isValidEndpoint(const QString &endpoint);
    [[nodiscard]] static bool isValidPairingCode(const QString &pairingCode);
    [[nodiscard]] static bool isValidSerial(const QString &serial);

private:
    [[nodiscard]] AdbResult run(const QStringList &arguments,
                                const std::atomic_bool *cancellation) const;
    [[nodiscard]] static AdbResult validationFailure(const QString &message);

    AdbBinaryInfo m_binary;
    AdbRunner m_runner;
    QString m_error;
};
