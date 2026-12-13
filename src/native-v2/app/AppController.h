#pragma once

#include "AdbDiscoverySnapshot.h"

#include <QObject>
#include <QString>
#include <QVariantList>

class AdbDiscoveryCoordinator;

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

public:
    explicit AppController(QObject *parent = nullptr);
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

    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void cancelDiscovery();

signals:
    void discoveryChanged();

private slots:
    void applyDiscoverySnapshot(const AdbDiscoverySnapshot &snapshot);

private:
    AdbDiscoveryCoordinator *m_discovery = nullptr;
    QString m_discoveryState = QStringLiteral("Not scanned");
    QString m_discoveryMessage = QStringLiteral("ADB device discovery has not run yet.");
    QVariantList m_devices;
    QVariantList m_services;
    QString m_mdnsStatus = QStringLiteral("Not scanned");
    bool m_discovering = false;
};
