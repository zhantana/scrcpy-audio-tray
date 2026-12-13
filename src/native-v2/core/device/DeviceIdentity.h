#pragma once

#include <QString>

enum class TransportKind {
    Unknown,
    Usb,
    Tcp,
    Mdns,
};

struct DeviceIdentity {
    QString serial;
    QString transportId;
    QString mdnsServiceInstance;
    QString endpoint;
    QString model;
    TransportKind transportKind = TransportKind::Unknown;

    [[nodiscard]] QString physicalKey() const;
    [[nodiscard]] QString transportKey() const;
    [[nodiscard]] bool refersToSamePhysicalDevice(const DeviceIdentity &other) const;
    [[nodiscard]] bool refersToSameTransport(const DeviceIdentity &other) const;
};
