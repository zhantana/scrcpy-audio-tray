#if defined(_WIN32)
#  define NOMINMAX
#endif

#include "AdbClient.h"
#include "AdbDeviceParser.h"
#include "AdbRunner.h"
#include "DeviceIdentity.h"

#include <QCoreApplication>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <thread>
#if defined(Q_OS_WIN)
#  include <windows.h>
#endif

class AdbRunnerTest final : public QObject {
    Q_OBJECT

private:
    QString helperPath() const {
        QString path = QCoreApplication::applicationDirPath()
            + QStringLiteral("/native-v2-process-helper");
#if defined(Q_OS_WIN)
        path += QStringLiteral(".exe");
#endif
        return path;
    }

    QString adbFixturePath() const {
        QString path = QCoreApplication::applicationDirPath() + QStringLiteral("/adb");
#if defined(Q_OS_WIN)
        path += QStringLiteral(".exe");
#endif
        return path;
    }

    QByteArray normalizeNewlines(QByteArray output) const {
        output.replace("\r\n", "\n");
        return output;
    }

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

    void adbBinaryProbeValidatesVersionAndPath() {
        const AdbBinaryInfo rejected = AdbClient::probe(helperPath());
        QVERIFY(!rejected.validated);
        const AdbBinaryInfo info = AdbClient::probe(adbFixturePath());
        QVERIFY2(info.validated, qPrintable(info.validationError));
        QCOMPARE(info.protocolVersion, QStringLiteral("1.0.41"));
        QCOMPARE(info.platformToolsVersion, QStringLiteral("35.0.2"));
        QVERIFY(info.executablePath == adbFixturePath());

        const AdbClient client(info);
        QVERIFY(client.isReady());
        const AdbResult result = client.version();
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));
        QVERIFY(result.persistentChildrenMayOutlive);
        QVERIFY(!result.processTreeContained);
    }

    void adbDevicesParserKeepsSameModelPhonesDistinct() {
        const AdbClient client(AdbClient::probe(adbFixturePath()));
        const AdbResult result = client.devices();
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));
        QVERIFY(result.persistentChildrenMayOutlive);
        QVERIFY(!result.processTreeContained);

        const AdbDevicesParseResult parsed =
            AdbDeviceParser::parseDevices(result.standardOutput);
        QCOMPARE(parsed.devices.size(), 4);
        QVERIFY(parsed.diagnostics.isEmpty());
        QCOMPARE(parsed.devices.at(0).identity.serial, QStringLiteral("R58M100001A"));
        QCOMPARE(parsed.devices.at(1).identity.serial, QStringLiteral("R58M100002B"));
        QCOMPARE(parsed.devices.at(0).identity.model, QStringLiteral("Pixel_7"));
        QCOMPARE(parsed.devices.at(1).identity.model, QStringLiteral("Pixel_7"));
        QVERIFY(!parsed.devices.at(0).identity.refersToSamePhysicalDevice(
            parsed.devices.at(1).identity));
        QCOMPARE(parsed.devices.at(0).identity.transportId, QStringLiteral("4"));
        QVERIFY(parsed.devices.at(0).identity.transportKind == TransportKind::Usb);
        QCOMPARE(parsed.devices.at(2).state, QStringLiteral("offline"));
        QVERIFY(parsed.devices.at(2).identity.transportKind == TransportKind::Tcp);
        QCOMPARE(parsed.devices.at(3).state, QStringLiteral("unauthorized"));
    }

    void adbMdnsParserPreservesExactServiceIdentity() {
        const AdbClient client(AdbClient::probe(adbFixturePath()));
        const AdbResult result = client.mdnsServices();
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));

        const AdbMdnsParseResult parsed =
            AdbDeviceParser::parseMdnsServices(result.standardOutput);
        QCOMPARE(parsed.services.size(), 1);
        QVERIFY(parsed.diagnostics.isEmpty());
        QCOMPARE(parsed.services.first().serviceInstance,
                 QStringLiteral("Pixel_8._adb-tls-connect._tcp."));
        QCOMPARE(parsed.services.first().serviceType,
                 QStringLiteral("_adb-tls-connect._tcp."));
        QCOMPARE(parsed.services.first().endpoint, QStringLiteral("192.0.2.50:37099"));
        QCOMPARE(parsed.services.first().identity.mdnsServiceInstance,
                 parsed.services.first().serviceInstance);
        QCOMPARE(parsed.services.first().identity.endpoint,
                 parsed.services.first().endpoint);
        QVERIFY(parsed.services.first().identity.transportKind == TransportKind::Mdns);
    }

    void adbPairConnectAndDeviceCommandsUseStructuredArguments() {
        const AdbClient client(AdbClient::probe(adbFixturePath()));

        const AdbResult connectResult = client.connect(QStringLiteral("192.0.2.50:5555"));
        QVERIFY(connectResult.succeeded());
        QCOMPARE(normalizeNewlines(connectResult.standardOutput),
                 QByteArray("connect\n192.0.2.50:5555\n"));
        QVERIFY(connectResult.persistentChildrenMayOutlive);

        const AdbResult pairResult =
            client.pair(QStringLiteral("[2001:db8::1]:5555"), QStringLiteral("123456"));
        QVERIFY(pairResult.succeeded());
        QCOMPARE(normalizeNewlines(pairResult.standardOutput),
                 QByteArray("pair\n[2001:db8::1]:5555\n123456\n"));

        const AdbResult stateResult = client.getState(QStringLiteral("R58M100001A"));
        QVERIFY(stateResult.succeeded());
        QCOMPARE(normalizeNewlines(stateResult.standardOutput),
                 QByteArray("-s\nR58M100001A\nget-state\n"));
    }

    void adbInputValidationRejectsMalformedValuesBeforeLaunch() {
        const AdbClient client(AdbClient::probe(adbFixturePath()));

        const AdbResult badEndpoint = client.connect(QStringLiteral("192.0.2.50:5555;shutdown"));
        QVERIFY(!badEndpoint.started);
        QVERIFY(!badEndpoint.errorString.isEmpty());

        const AdbResult badPort = client.connect(QStringLiteral("192.0.2.50:65536"));
        QVERIFY(!badPort.started);

        const AdbResult badPairingCode =
            client.pair(QStringLiteral("phone.local:5555"), QStringLiteral("１２３４５６"));
        QVERIFY(!badPairingCode.started);

        const AdbResult badSerial = client.getState(QStringLiteral("-s;other-device"));
        QVERIFY(!badSerial.started);
    }

    void adbEndpointAndPairingValidatorsCoverIpv4DnsAndIpv6() {
        QVERIFY(AdbClient::isValidEndpoint(QStringLiteral("192.0.2.1:5555")));
        QVERIFY(AdbClient::isValidEndpoint(QStringLiteral("phone.local:5555")));
        QVERIFY(AdbClient::isValidEndpoint(QStringLiteral("[2001:db8::1]:5555")));
        QVERIFY(!AdbClient::isValidEndpoint(QStringLiteral("2001:db8::1:5555")));
        QVERIFY(!AdbClient::isValidEndpoint(QStringLiteral("host:0")));
        QVERIFY(!AdbClient::isValidEndpoint(QStringLiteral("bad host:5555")));
        QVERIFY(AdbClient::isValidPairingCode(QStringLiteral("123456")));
        QVERIFY(!AdbClient::isValidPairingCode(QStringLiteral("12345")));
        QVERIFY(!AdbClient::isValidPairingCode(QStringLiteral("１２３４５６")));
    }

    void argumentBoundariesRemainLiteral() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--echo-args"),
                             QStringLiteral("argument with spaces"),
                             QStringLiteral("&"),
                             QStringLiteral("quote\\\"value"),
                             QStringLiteral("末尾反斜杠\\"),
                             QStringLiteral(""),
                             QStringLiteral("中文参数")};

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));
        QByteArray normalizedOutput = result.standardOutput;
        normalizedOutput.replace("\r\n", "\n");
        QByteArray expected = QByteArray("argument with spaces\n&\nquote\\\"value\n");
        expected += QStringLiteral("末尾反斜杠\\").toUtf8();
        expected += QByteArray("\n\n");
        expected += QStringLiteral("中文参数\n").toUtf8();
        QCOMPARE(normalizedOutput, expected);
    }

    void invalidExecutableFailsWithoutStarting() {
        AdbCommand command;
        command.executablePath = helperPath() + QStringLiteral(".does-not-exist");
        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY(!result.started);
        QVERIFY(!result.errorString.isEmpty());
    }

    void outputIsDrainedButBounded() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--flood"), QStringLiteral("262144")};
        command.timeoutMs = 5000;
        command.maxStdoutBytes = 1024;
        command.maxStderrBytes = 512;

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));
        QVERIFY(result.outputTruncated);
        QCOMPARE(result.standardOutput.size(), 1024);
        QCOMPARE(result.standardError.size(), 512);
    }

    void timeoutStopsLongRunningChild() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--sleep-ms"), QStringLiteral("5000")};
        command.timeoutMs = 100;
        command.startupTimeoutMs = 2000;

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY(result.started);
        QVERIFY(result.processTreeContained);
        QVERIFY(result.timedOut);
        QVERIFY(!result.succeeded());
    }

    void cancellationStopsLongRunningChild() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--sleep-ms"), QStringLiteral("5000")};
        command.timeoutMs = 10000;

        std::atomic_bool cancellation{false};
        AdbResult result;
        std::thread worker([&] {
            result = AdbRunner{}.run(command, &cancellation);
        });
        QThread::msleep(100);
        cancellation.store(true, std::memory_order_relaxed);
        worker.join();

        QVERIFY(result.started);
        QVERIFY(result.processTreeContained);
        QVERIFY(result.cancelled);
        QVERIFY(!result.succeeded());
    }

#if defined(Q_OS_WIN)
    void timeoutKillsDescendantProcesses() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--spawn-child")};
        command.timeoutMs = 300;

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY(result.started);
        QVERIFY(result.processTreeContained);
        QVERIFY(result.timedOut);
        bool pidOk = false;
        const qint64 childPid = QString::fromUtf8(result.standardOutput).trimmed()
                                    .toLongLong(&pidOk);
        QVERIFY(pidOk);
        QVERIFY(childPid > 0);

        HANDLE child = OpenProcess(SYNCHRONIZE, FALSE,
                                   static_cast<DWORD>(childPid));
        if (child) {
            const DWORD wait = WaitForSingleObject(child, 3000);
            CloseHandle(child);
            QCOMPARE(wait, static_cast<DWORD>(WAIT_OBJECT_0));
        } else {
            QCOMPARE(GetLastError(), static_cast<DWORD>(ERROR_INVALID_PARAMETER));
        }
    }

    void cancellationKillsDescendantProcesses() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--spawn-child")};
        command.timeoutMs = 10000;

        std::atomic_bool cancellation{false};
        AdbResult result;
        std::thread worker([&] {
            result = AdbRunner{}.run(command, &cancellation);
        });
        QThread::msleep(500);
        cancellation.store(true, std::memory_order_relaxed);
        worker.join();

        QVERIFY(result.started);
        QVERIFY(result.processTreeContained);
        QVERIFY(result.cancelled);
        bool pidOk = false;
        const qint64 childPid = QString::fromUtf8(result.standardOutput).trimmed()
                                    .toLongLong(&pidOk);
        QVERIFY(pidOk);
        QVERIFY(childPid > 0);

        HANDLE child = OpenProcess(SYNCHRONIZE, FALSE,
                                   static_cast<DWORD>(childPid));
        if (child) {
            const DWORD wait = WaitForSingleObject(child, 3000);
            CloseHandle(child);
            QCOMPARE(wait, static_cast<DWORD>(WAIT_OBJECT_0));
        } else {
            QCOMPARE(GetLastError(), static_cast<DWORD>(ERROR_INVALID_PARAMETER));
        }
    }
    void preservePersistentChildrenLeavesDescendantAlive() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--spawn-child")};
        command.timeoutMs = 300;
        command.processTreePolicy = ProcessTreePolicy::PreservePersistentChildren;

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY(result.started);
        QVERIFY(!result.processTreeContained);
        QVERIFY(result.persistentChildrenMayOutlive);
        QVERIFY(result.timedOut);

        bool pidOk = false;
        const qint64 childPid = QString::fromUtf8(result.standardOutput).trimmed()
                                    .toLongLong(&pidOk);
        QVERIFY(pidOk);
        QVERIFY(childPid > 0);

        HANDLE child = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE,
                                   static_cast<DWORD>(childPid));
        QVERIFY2(child != nullptr, "persistent test descendant should still exist");
        QCOMPARE(WaitForSingleObject(child, 0), static_cast<DWORD>(WAIT_TIMEOUT));
        QVERIFY(TerminateProcess(child, 1));
        QCOMPARE(WaitForSingleObject(child, 3000), static_cast<DWORD>(WAIT_OBJECT_0));
        CloseHandle(child);
    }

    void preservePersistentChildrenSurviveCancellation() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--spawn-child")};
        command.timeoutMs = 10000;
        command.processTreePolicy = ProcessTreePolicy::PreservePersistentChildren;

        std::atomic_bool cancellation{false};
        AdbResult result;
        std::thread worker([&] {
            result = AdbRunner{}.run(command, &cancellation);
        });
        QThread::msleep(500);
        cancellation.store(true, std::memory_order_relaxed);
        worker.join();

        QVERIFY(result.started);
        QVERIFY(!result.processTreeContained);
        QVERIFY(result.persistentChildrenMayOutlive);
        QVERIFY(result.cancelled);

        bool pidOk = false;
        const qint64 childPid = QString::fromUtf8(result.standardOutput).trimmed()
                                    .toLongLong(&pidOk);
        QVERIFY(pidOk);
        QVERIFY(childPid > 0);

        HANDLE child = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE,
                                   static_cast<DWORD>(childPid));
        QVERIFY2(child != nullptr, "persistent test descendant should still exist");
        const DWORD initialWait = WaitForSingleObject(child, 0);
        const BOOL terminated = TerminateProcess(child, 1);
        const DWORD finalWait = WaitForSingleObject(child, 3000);
        CloseHandle(child);
        QCOMPARE(initialWait, static_cast<DWORD>(WAIT_TIMEOUT));
        QVERIFY(terminated);
        QCOMPARE(finalWait, static_cast<DWORD>(WAIT_OBJECT_0));
    }

#endif
};

QTEST_GUILESS_MAIN(AdbRunnerTest)
#include "AdbRunnerTest.moc"
