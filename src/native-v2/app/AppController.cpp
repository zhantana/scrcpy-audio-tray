#include "AppController.h"

#include "AdbDiscoveryCoordinator.h"
#include "AdbDiscoverySnapshot.h"
#include "AdbWirelessOperationCoordinator.h"
#include "AdbClient.h"

#include <QVariantMap>

AppController::AppController(QObject *parent)
    : AppController(QString{}, parent) {
}

AppController::AppController(const QString &adbPath, QObject *parent)
    : QObject(parent),
      m_discovery(new AdbDiscoveryCoordinator(adbPath, this)),
      m_wirelessOperation(new AdbWirelessOperationCoordinator(adbPath, this)) {
    QObject::connect(m_discovery, &AdbDiscoveryCoordinator::discoveringChanged,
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
    QObject::connect(m_discovery, &AdbDiscoveryCoordinator::snapshotReady,
            this, &AppController::applyDiscoverySnapshot);
    QObject::connect(m_wirelessOperation, &AdbWirelessOperationCoordinator::activeChanged,
            this, [this](bool active) {
        m_wirelessOperationActive = active;
        if (active)
            m_wirelessOperationState = QStringLiteral("Running");
        emit discoveryChanged();
    });
    QObject::connect(m_wirelessOperation, &AdbWirelessOperationCoordinator::operationFinished,
            this, &AppController::applyWirelessOperationResult);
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

QVariantList AppController::discoveredServices() const {
    return m_services;
}

QString AppController::mdnsStatus() const {
    return m_mdnsStatus;
}

bool AppController::discovering() const {
    return m_discovering;
}

bool AppController::wirelessOperationActive() const {
    return m_wirelessOperationActive;
}

QString AppController::wirelessOperationState() const {
    return m_wirelessOperationState;
}

QString AppController::wirelessOperationMessage() const {
    return m_wirelessOperationMessage;
}

void AppController::refreshDevices() {
    if (m_wirelessOperationActive) {
        m_wirelessOperationMessage = QStringLiteral("Wait for the current wireless ADB operation to finish.");
        emit discoveryChanged();
        return;
    }
    m_discovery->refresh();
}

void AppController::cancelDiscovery() {
    m_discovery->cancel();
}

bool AppController::pairWirelessDevice(const QString &endpoint, QString pairingCode) {
    if (m_wirelessOperationActive || m_discovering) {
        m_wirelessOperationMessage = QStringLiteral("Wait for the current ADB operation to finish.");
        pairingCode.fill(QChar(0));
        pairingCode.clear();
        emit discoveryChanged();
        return false;
    }
    if (!AdbClient::isValidEndpoint(endpoint)
        || !AdbClient::isValidPairingCode(pairingCode)) {
        m_wirelessOperationState = QStringLiteral("Invalid input");
        m_wirelessOperationMessage = QStringLiteral("Enter a valid pairing host:port and exactly six ASCII digits.");
        pairingCode.fill(QChar(0));
        pairingCode.clear();
        emit discoveryChanged();
        return false;
    }

    const bool accepted = m_wirelessOperation->pair(endpoint.trimmed(), pairingCode);
    pairingCode.fill(QChar(0));
    pairingCode.clear();
    if (!accepted) {
        m_wirelessOperationState = QStringLiteral("Busy");
        m_wirelessOperationMessage = QStringLiteral("Another wireless ADB operation is already running.");
        emit discoveryChanged();
    }
    return accepted;
}

bool AppController::connectWirelessService(const QString &endpoint) {
    if (m_wirelessOperationActive || m_discovering) {
        m_wirelessOperationMessage = QStringLiteral("Wait for device discovery or the current ADB operation to finish.");
        emit discoveryChanged();
        return false;
    }
    if (!m_mdnsQuerySucceeded) {
        m_wirelessOperationMessage = QStringLiteral("Refresh discovery before connecting to a wireless service.");
        emit discoveryChanged();
        return false;
    }

    bool selectedService = false;
    for (const QVariant &value : m_services) {
        const QVariantMap service = value.toMap();
        if (service.value(QStringLiteral("endpoint")).toString() == endpoint
            && service.value(QStringLiteral("serviceType")).toString()
                == QStringLiteral("_adb-tls-connect._tcp.")) {
            selectedService = true;
            break;
        }
    }
    if (!selectedService || !AdbClient::isValidEndpoint(endpoint)) {
        m_wirelessOperationMessage = QStringLiteral("Select a current advertised wireless connect service.");
        emit discoveryChanged();
        return false;
    }

    const bool accepted = m_wirelessOperation->connectService(endpoint);
    if (!accepted) {
        m_wirelessOperationState = QStringLiteral("Busy");
        m_wirelessOperationMessage = QStringLiteral("Another wireless ADB operation is already running.");
        emit discoveryChanged();
    }
    return accepted;
}

void AppController::cancelWirelessOperation() {
    m_wirelessOperation->cancel();
}

void AppController::applyDiscoverySnapshot(const AdbDiscoverySnapshot &snapshot) {
    m_mdnsQuerySucceeded = snapshot.mdnsQuerySucceeded;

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
    QVariantList services;
    for (const AdbMdnsServiceRecord &record : snapshot.mdnsServices) {
        QVariantMap item;
        item.insert(QStringLiteral("serviceInstance"), record.serviceInstance);
        item.insert(QStringLiteral("serviceType"), record.serviceType);
        item.insert(QStringLiteral("endpoint"), record.endpoint);
        services.push_back(item);
    }
    m_services = services;
    if (snapshot.state == AdbDiscoveryState::Ready) {
        if (!snapshot.mdnsQuerySucceeded) {
            m_mdnsStatus = QStringLiteral("Wireless service query unavailable");
        } else if (m_services.isEmpty()) {
            m_mdnsStatus = QStringLiteral("No advertised wireless debugging services found");
        } else {
            m_mdnsStatus = QStringLiteral("%1 advertised service(s)").arg(m_services.size());
        }
    } else if (snapshot.state == AdbDiscoveryState::Error) {
        m_mdnsStatus = QStringLiteral("Not available until ADB discovery succeeds");
    } else {
        m_mdnsStatus = QStringLiteral("Not scanned");
    }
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

void AppController::applyWirelessOperationResult(
    const AdbWirelessOperationResult &result) {
    if (result.generation == 0)
        return;

    switch (result.state) {
    case AdbWirelessOperationState::Succeeded:
        m_wirelessOperationState = result.kind == AdbWirelessOperationKind::Pair
            ? QStringLiteral("Paired")
            : QStringLiteral("Connected");
        break;
    case AdbWirelessOperationState::Cancelled:
        m_wirelessOperationState = QStringLiteral("Cancelled");
        break;
    case AdbWirelessOperationState::Failed:
    default:
        m_wirelessOperationState = QStringLiteral("Failed");
        break;
    }

    m_wirelessOperationMessage = result.message;
    emit discoveryChanged();

    // Pairing only refreshes discovery. It never issues adb connect.
    // A successful explicit connect also refreshes the observed device state.
    if (result.state == AdbWirelessOperationState::Succeeded)
        refreshDevices();
}
