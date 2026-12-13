#include "AppController.h"

#include "AdbDiscoveryCoordinator.h"
#include "AdbDiscoverySnapshot.h"

#include <QVariantMap>

AppController::AppController(QObject *parent)
    : QObject(parent),
      m_discovery(new AdbDiscoveryCoordinator({}, this)) {
    connect(m_discovery, &AdbDiscoveryCoordinator::discoveringChanged,
            this, [this](bool discovering) {
        m_discovering = discovering;
        if (discovering) {
            m_discoveryState = QStringLiteral("Discovering");
            m_discoveryMessage = QStringLiteral("Searching configured SDK locations and PATH for ADB…");
        } else if (m_discoveryState == QStringLiteral("Discovering")) {
            m_discoveryState = QStringLiteral("Not scanned");
        }
        emit discoveryChanged();
    });
    connect(m_discovery, &AdbDiscoveryCoordinator::snapshotReady,
            this, &AppController::applyDiscoverySnapshot);
}

AppController::~AppController() = default;

QString AppController::applicationVersion() const {
    return QStringLiteral("3.0.0");
}

QString AppController::connectionStatus() const {
    if (m_discoveryState == QStringLiteral("Error"))
        return QStringLiteral("ADB unavailable");
    if (m_discoveryState == QStringLiteral("Ready")) {
        if (m_devices.isEmpty()) return QStringLiteral("No devices found");
        return QStringLiteral("%1 device(s) discovered").arg(m_devices.size());
    }
    return QStringLiteral("No device connected");
}

QString AppController::sessionStatus() const {
    return QStringLiteral("No active session");
}

QString AppController::discoveryState() const {
    return m_discoveryState;
}

QString AppController::discoveryMessage() const {
    return m_discoveryMessage;
}

QVariantList AppController::discoveredDevices() const {
    return m_devices;
}

bool AppController::discovering() const {
    return m_discovering;
}

void AppController::refreshDevices() {
    m_discovery->refresh();
}

void AppController::cancelDiscovery() {
    m_discovery->cancel();
}

void AppController::applyDiscoverySnapshot(const AdbDiscoverySnapshot &snapshot) {
    QVariantList devices;
    for (const AdbDeviceRecord &record : snapshot.devices) {
        QString transport;
        switch (record.identity.transportKind) {
        case TransportKind::Usb: transport = QStringLiteral("USB"); break;
        case TransportKind::Tcp: transport = QStringLiteral("Wi-Fi / TCP"); break;
        case TransportKind::Mdns: transport = QStringLiteral("mDNS"); break;
        default: transport = QStringLiteral("Unknown"); break;
        }
        QVariantMap item;
        item.insert(QStringLiteral("serial"), record.identity.serial);
        item.insert(QStringLiteral("model"), record.identity.model.isEmpty()
            ? QStringLiteral("Android device") : record.identity.model);
        item.insert(QStringLiteral("state"), record.state);
        item.insert(QStringLiteral("transport"), transport);
        item.insert(QStringLiteral("transportId"), record.identity.transportId);
        devices.push_back(item);
    }

    m_devices = devices;
    switch (snapshot.state) {
    case AdbDiscoveryState::Ready:
        m_discoveryState = QStringLiteral("Ready");
        m_discoveryMessage = QStringLiteral("%1 device(s) reported by ADB. No forwarding session is active.")
            .arg(m_devices.size());
        if (!snapshot.diagnostics.isEmpty())
            m_discoveryMessage += QStringLiteral(" Some optional discovery details could not be read.");
        break;
    case AdbDiscoveryState::Error:
        m_discoveryState = QStringLiteral("Error");
        m_discoveryMessage = snapshot.error;
        break;
    case AdbDiscoveryState::Cancelled:
        m_discoveryState = QStringLiteral("Cancelled");
        m_discoveryMessage = QStringLiteral("Device discovery was cancelled.");
        break;
    default:
        m_discoveryState = QStringLiteral("Not scanned");
        m_discoveryMessage = QStringLiteral("ADB device discovery has not run yet.");
        break;
    }
    emit discoveryChanged();
}
