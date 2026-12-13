#include "DeviceIdentity.h"

namespace {
QString normalized(const QString &value) {
    return value.trimmed().toCaseFolded();
}
}

QString DeviceIdentity::physicalKey() const {
    if (!serial.trimmed().isEmpty()) {
        return QStringLiteral("serial:") + serial.trimmed();
    }
    if (!mdnsServiceInstance.trimmed().isEmpty()) {
        return QStringLiteral("mdns:") + normalized(mdnsServiceInstance);
    }
    if (!endpoint.trimmed().isEmpty()) {
        return QStringLiteral("endpoint:") + normalized(endpoint);
    }
    return {};
}

QString DeviceIdentity::transportKey() const {
    if (!transportId.trimmed().isEmpty()) {
        return QStringLiteral("transport-id:") + transportId.trimmed();
    }

    const QString physical = physicalKey();
    if (physical.isEmpty()) {
        return {};
    }

    const QString kind = [this]() {
        switch (transportKind) {
        case TransportKind::Usb: return QStringLiteral("usb");
        case TransportKind::Tcp: return QStringLiteral("tcp");
        case TransportKind::Mdns: return QStringLiteral("mdns");
        case TransportKind::Unknown: return QStringLiteral("unknown");
        }
        return QStringLiteral("unknown");
    }();

    return kind + QLatin1Char(':') + physical + QLatin1Char(':') + normalized(endpoint);
}

bool DeviceIdentity::refersToSamePhysicalDevice(const DeviceIdentity &other) const {
    if (!serial.trimmed().isEmpty() && !other.serial.trimmed().isEmpty()) {
        return serial.trimmed() == other.serial.trimmed();
    }

    if (!mdnsServiceInstance.trimmed().isEmpty()
        && !other.mdnsServiceInstance.trimmed().isEmpty()) {
        return normalized(mdnsServiceInstance) == normalized(other.mdnsServiceInstance);
    }

    if (!endpoint.trimmed().isEmpty() && !other.endpoint.trimmed().isEmpty()
        && transportKind == other.transportKind) {
        return normalized(endpoint) == normalized(other.endpoint);
    }

    return false;
}

bool DeviceIdentity::refersToSameTransport(const DeviceIdentity &other) const {
    const QString left = transportKey();
    const QString right = other.transportKey();
    return !left.isEmpty() && left == right;
}
