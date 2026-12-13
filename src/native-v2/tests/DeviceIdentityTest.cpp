#include "DeviceIdentity.h"

#include <QtTest>

class DeviceIdentityTest final : public QObject {
    Q_OBJECT

private slots:
    void sameModelDifferentSerialsAreDistinct() {
        DeviceIdentity first;
        first.serial = QStringLiteral("R58M100001A");
        first.model = QStringLiteral("Pixel 9");
        first.transportKind = TransportKind::Usb;

        DeviceIdentity second;
        second.serial = QStringLiteral("R58M100002B");
        second.model = QStringLiteral("Pixel 9");
        second.transportKind = TransportKind::Usb;

        QVERIFY(!first.refersToSamePhysicalDevice(second));
        QVERIFY(!first.refersToSameTransport(second));
    }

    void sameSerialAcrossTransportsIsOnePhysicalDevice() {
        DeviceIdentity usb;
        usb.serial = QStringLiteral("R58M100001A");
        usb.transportId = QStringLiteral("4");
        usb.transportKind = TransportKind::Usb;

        DeviceIdentity tcp;
        tcp.serial = QStringLiteral("R58M100001A");
        tcp.transportId = QStringLiteral("7");
        tcp.transportKind = TransportKind::Tcp;
        tcp.endpoint = QStringLiteral("192.0.2.20:5555");

        QVERIFY(usb.refersToSamePhysicalDevice(tcp));
        QVERIFY(!usb.refersToSameTransport(tcp));
    }

    void mdnsFallbackUsesExactServiceIdentity() {
        DeviceIdentity first;
        first.mdnsServiceInstance = QStringLiteral("phone-one._adb-tls-connect._tcp.local");
        first.model = QStringLiteral("Same Model");
        first.transportKind = TransportKind::Mdns;

        DeviceIdentity same;
        same.mdnsServiceInstance = QStringLiteral("PHONE-ONE._ADB-TLS-CONNECT._TCP.LOCAL");
        same.transportKind = TransportKind::Mdns;

        DeviceIdentity other;
        other.mdnsServiceInstance = QStringLiteral("phone-two._adb-tls-connect._tcp.local");
        other.model = QStringLiteral("Same Model");
        other.transportKind = TransportKind::Mdns;

        QVERIFY(first.refersToSamePhysicalDevice(same));
        QVERIFY(!first.refersToSamePhysicalDevice(other));
    }

    void modelNameIsNeverAnIdentityKey() {
        DeviceIdentity first;
        first.model = QStringLiteral("Generic Android");
        DeviceIdentity second;
        second.model = QStringLiteral("Generic Android");

        QVERIFY(first.physicalKey().isEmpty());
        QVERIFY(second.physicalKey().isEmpty());
        QVERIFY(!first.refersToSamePhysicalDevice(second));
    }
};

QTEST_GUILESS_MAIN(DeviceIdentityTest)
#include "DeviceIdentityTest.moc"
