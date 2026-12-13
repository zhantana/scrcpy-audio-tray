#pragma once

#include "AdbDiscoverySnapshot.h"
#include "AdbWirelessOperationResult.h"

#include <QObject>
#include <QString>
#include <QVariantList>

class AdbDiscoveryCoordinator;
class AdbWirelessOperationCoordinator;

class AppController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString applicationVersion READ applicationVersion CONSTANT)
    Q_PROPERTY(QString connectionStatus READ connectionStatus NOTIFY discoveryChanged)
    Q_PROPERTY(QString sessionStatus READ sessionStatus CONSTANT)
    Q_PROPERTY(QString discoveryState READ discoveryState NOTIFY discoveryChanged)
    Q_PROPERTY(QString discoveryMessage READ discoveryMessage NOTIFY discoveryChanged)
    Q_PROPERTY(QVariantList discoveredDevices READ discoveredDevices NOTIFY discoveryChanged)
    Q_PROPERTY(QVariantList discoveredServices READ discoveredServices NOTIFY discoveryChanged)
    Q_PROPERTY(QString mdnsStatus READ mdnsStatus NOTIFY discoveryChanged)
    Q_PROPERTY(bool discovering READ discovering NOTIFY discoveryChanged)
    Q_PROPERTY(bool wirelessOperationActive READ wirelessOperationActive NOTIFY discoveryChanged)
    Q_PROPERTY(QString wirelessOperationState READ wirelessOperationState NOTIFY discoveryChanged)
    Q_PROPERTY(QString wirelessOperationMessage READ wirelessOperationMessage NOTIFY discoveryChanged)

public:
    explicit AppController(QObject *parent = nullptr);
    AppController(const QString &adbPath, QObject *parent = nullptr);
    ~AppController() override;

    [[nodiscard]] QString applicationVersion() const;
    [[nodiscard]] QString connectionStatus() const;
    [[nodiscard]] QString sessionStatus() const;
    [[nodiscard]] QString discoveryState() const;
    [[nodiscard]] QString discoveryMessage() const;
    [[nodiscard]] QVariantList discoveredDevices() const;
    [[nodiscard]] QVariantList discoveredServices() const;
    [[nodiscard]] QString mdnsStatus() const;
    [[nodiscard]] bool discovering() const;
    [[nodiscard]] bool wirelessOperationActive() const;
    [[nodiscard]] QString wirelessOperationState() const;
    [[nodiscard]] QString wirelessOperationMessage() const;

    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void cancelDiscovery();
    Q_INVOKABLE bool pairWirelessDevice(const QString &endpoint, QString pairingCode);
    Q_INVOKABLE bool connectWirelessService(const QString &endpoint);
    Q_INVOKABLE void cancelWirelessOperation();

signals:
    void discoveryChanged();

private slots:
    void applyDiscoverySnapshot(const AdbDiscoverySnapshot &snapshot);
    void applyWirelessOperationResult(const AdbWirelessOperationResult &result);

private:
    AdbDiscoveryCoordinator *m_discovery = nullptr;
    AdbWirelessOperationCoordinator *m_wirelessOperation = nullptr;
    QString m_discoveryState = QStringLiteral("Not scanned");
    QString m_discoveryMessage = QStringLiteral("ADB device discovery has not run yet.");
    QVariantList m_devices;
    QVariantList m_services;
    QString m_mdnsStatus = QStringLiteral("Not scanned");
    QString m_wirelessOperationState = QStringLiteral("Idle");
    QString m_wirelessOperationMessage = QStringLiteral("Wireless debugging is not active.");
    bool m_mdnsQuerySucceeded = false;
    bool m_wirelessOperationActive = false;
    bool m_discovering = false;
};
