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
            m_discoveryState = QStringLiteral("正在发现设备");
            m_discoveryMessage = QStringLiteral("正在 SDK 配置目录和 PATH 中查找 ADB…");
        } else if (m_discoveryState == QStringLiteral("正在发现设备")) {
            m_discoveryState = QStringLiteral("尚未扫描");
        }
        emit discoveryChanged();
    });
    QObject::connect(m_discovery, &AdbDiscoveryCoordinator::snapshotReady,
            this, &AppController::applyDiscoverySnapshot);
    QObject::connect(m_wirelessOperation, &AdbWirelessOperationCoordinator::activeChanged,
            this, [this](bool active) {
        m_wirelessOperationActive = active;
        if (active)
            m_wirelessOperationState = QStringLiteral("正在执行");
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
    if (m_discoveryState == QStringLiteral("错误"))
        return QStringLiteral("ADB 不可用");
    if (m_discoveryState == QStringLiteral("就绪")) {
        if (m_devices.isEmpty()) return QStringLiteral("未发现设备");
        return QStringLiteral("已发现 %1 台设备").arg(m_devices.size());
    }
    return QStringLiteral("当前没有已连接设备");
}

QString AppController::sessionStatus() const {
    return QStringLiteral("当前没有活动会话");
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
        m_wirelessOperationMessage = QStringLiteral("请等待当前无线 ADB 操作完成。");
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
        m_wirelessOperationMessage = QStringLiteral("请等待当前 ADB 操作完成。");
        pairingCode.fill(QChar(0));
        pairingCode.clear();
        emit discoveryChanged();
        return false;
    }
    if (!AdbClient::isValidEndpoint(endpoint)
        || !AdbClient::isValidPairingCode(pairingCode)) {
        m_wirelessOperationState = QStringLiteral("输入无效");
        m_wirelessOperationMessage = QStringLiteral("请输入有效的配对地址（主机:端口）和恰好六位 ASCII 数字配对码。");
        pairingCode.fill(QChar(0));
        pairingCode.clear();
        emit discoveryChanged();
        return false;
    }

    const bool accepted = m_wirelessOperation->pair(endpoint.trimmed(), pairingCode);
    pairingCode.fill(QChar(0));
    pairingCode.clear();
    if (!accepted) {
        m_wirelessOperationState = QStringLiteral("操作忙碌");
        m_wirelessOperationMessage = QStringLiteral("已有另一项无线 ADB 操作正在执行。");
        emit discoveryChanged();
    }
    return accepted;
}

bool AppController::connectWirelessService(const QString &endpoint) {
    if (m_wirelessOperationActive || m_discovering) {
        m_wirelessOperationMessage = QStringLiteral("请等待设备发现或当前 ADB 操作完成。");
        emit discoveryChanged();
        return false;
    }
    if (!m_mdnsQuerySucceeded) {
        m_wirelessOperationMessage = QStringLiteral("连接无线服务前，请先刷新设备发现结果。");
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
        m_wirelessOperationMessage = QStringLiteral("请选择当前发现结果中公布的无线连接服务。");
        emit discoveryChanged();
        return false;
    }

    const bool accepted = m_wirelessOperation->connectService(endpoint);
    if (!accepted) {
        m_wirelessOperationState = QStringLiteral("操作忙碌");
        m_wirelessOperationMessage = QStringLiteral("已有另一项无线 ADB 操作正在执行。");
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
            m_mdnsStatus = QStringLiteral("无法查询无线调试服务");
        } else if (m_services.isEmpty()) {
            m_mdnsStatus = QStringLiteral("未发现已公布的无线调试服务");
        } else {
            m_mdnsStatus = QStringLiteral("已发现 %1 项服务").arg(m_services.size());
        }
    } else if (snapshot.state == AdbDiscoveryState::Error) {
        m_mdnsStatus = QStringLiteral("ADB 设备发现成功后才可查询");
    } else {
        m_mdnsStatus = QStringLiteral("尚未扫描");
    }
    switch (snapshot.state) {
    case AdbDiscoveryState::Ready:
        m_discoveryState = QStringLiteral("就绪");
        m_discoveryMessage = QStringLiteral("ADB 返回 %1 台设备；当前未启动转发会话。")
            .arg(m_devices.size());
        if (!snapshot.diagnostics.isEmpty())
            m_discoveryMessage += QStringLiteral(" 部分可选发现信息读取失败。");
        break;
    case AdbDiscoveryState::Error:
        m_discoveryState = QStringLiteral("错误");
        m_discoveryMessage = QStringLiteral("ADB 设备发现失败，请检查 ADB 安装、设备授权和连接状态。");
        break;
    case AdbDiscoveryState::Cancelled:
        m_discoveryState = QStringLiteral("已取消");
        m_discoveryMessage = QStringLiteral("设备发现已取消。");
        break;
    default:
        m_discoveryState = QStringLiteral("尚未扫描");
        m_discoveryMessage = QStringLiteral("尚未执行 ADB 设备发现。");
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
            ? QStringLiteral("配对成功")
            : QStringLiteral("连接成功");
        break;
    case AdbWirelessOperationState::Cancelled:
        m_wirelessOperationState = QStringLiteral("已取消");
        break;
    case AdbWirelessOperationState::Failed:
    default:
        m_wirelessOperationState = QStringLiteral("执行失败");
        break;
    }

    m_wirelessOperationMessage = result.message;
    emit discoveryChanged();

    // Pairing only refreshes discovery. It never issues adb connect.
    // A successful explicit connect also refreshes the observed device state.
    if (result.state == AdbWirelessOperationState::Succeeded)
        refreshDevices();
}
