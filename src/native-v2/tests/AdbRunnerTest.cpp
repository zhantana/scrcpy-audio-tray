#if defined(_WIN32)
#  define NOMINMAX
#endif

#include "AdbBinaryResolver.h"
#include "AppController.h"
#include "AdbClient.h"
#include "AdbDiscoveryCoordinator.h"
#include "AdbDeviceParser.h"
#include "AdbRunner.h"
#include "AdbWirelessOperationCoordinator.h"
#include "DeviceIdentity.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QThread>
#include <QMetaMethod>
#include <QtTest>

#include <atomic>
#include <cstdio>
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

    QString copyAdbFixture(QTemporaryDir &directory) const {
        QString path = directory.filePath("adb");
#if defined(Q_OS_WIN)
        path += QStringLiteral(".exe");
#endif
        if (!QFile::copy(helperPath(), path))
            return {};
        return path;
    }

    bool createFixtureFlag(const QTemporaryDir &directory, const QString &name) const {
        QFile flag(directory.filePath(name));
        return flag.open(QIODevice::WriteOnly);
    }

    QByteArray normalizeNewlines(QByteArray output) const {
        output.replace("\r\n", "\n");
        return output;
    }

private slots:

    void init() {
        std::fprintf(stderr, "[test-case] begin %s\\n", QTest::currentTestFunction());
        std::fflush(stderr);
    }

    void cleanup() {
        std::fprintf(stderr, "[test-case] end %s\\n", QTest::currentTestFunction());
        std::fflush(stderr);
    }

    void appControllerExposesAdvertisedMdnsServicesSeparately() {
        AppController controller;
        AdbDiscoverySnapshot snapshot;
        snapshot.state = AdbDiscoveryState::Ready;
        snapshot.deviceListSucceeded = true;
        snapshot.mdnsQuerySucceeded = true;

        AdbMdnsServiceRecord service;
        service.serviceInstance = QStringLiteral("Pixel_8._adb-tls-connect._tcp.");
        service.serviceType = QStringLiteral("_adb-tls-connect._tcp.");
        service.endpoint = QStringLiteral("192.0.2.50:37099");
        snapshot.mdnsServices.push_back(service);

        QVERIFY(QMetaObject::invokeMethod(
            &controller, "applyDiscoverySnapshot", Qt::DirectConnection,
            Q_ARG(AdbDiscoverySnapshot, snapshot)));

        QCOMPARE(controller.discoveredServices().size(), 1);
        const QVariantMap item = controller.discoveredServices().first().toMap();
        QCOMPARE(item.value(QStringLiteral("serviceInstance")).toString(),
                 service.serviceInstance);
        QCOMPARE(item.value(QStringLiteral("serviceType")).toString(),
                 service.serviceType);
        QCOMPARE(item.value(QStringLiteral("endpoint")).toString(),
                 service.endpoint);
        QCOMPARE(controller.mdnsStatus(), QStringLiteral("1 advertised service(s)"));
        QCOMPARE(controller.sessionStatus(), QStringLiteral("No active session"));
    }

    void appControllerDistinguishesMdnsFailureFromEmptySuccess() {
        AppController controller;
        AdbDiscoverySnapshot snapshot;
        snapshot.state = AdbDiscoveryState::Ready;
        snapshot.deviceListSucceeded = true;
        snapshot.mdnsQuerySucceeded = false;

        QVERIFY(QMetaObject::invokeMethod(
            &controller, "applyDiscoverySnapshot", Qt::DirectConnection,
            Q_ARG(AdbDiscoverySnapshot, snapshot)));
        QVERIFY(controller.discoveredServices().isEmpty());
        QCOMPARE(controller.mdnsStatus(),
                 QStringLiteral("Wireless service query unavailable"));

        snapshot.mdnsQuerySucceeded = true;
        QVERIFY(QMetaObject::invokeMethod(
            &controller, "applyDiscoverySnapshot", Qt::DirectConnection,
            Q_ARG(AdbDiscoverySnapshot, snapshot)));
        QCOMPARE(controller.mdnsStatus(),
                 QStringLiteral("No advertised wireless debugging services found"));
    }

    void asynchronousDiscoveryPublishesTypedDeviceSnapshot() {
        AdbDiscoveryCoordinator coordinator(adbFixturePath());
        QSignalSpy snapshots(&coordinator, &AdbDiscoveryCoordinator::snapshotReady);
        QVERIFY(snapshots.isValid());

        coordinator.refresh();
        QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() == 1, 10000);

        const AdbDiscoverySnapshot snapshot =
            qvariant_cast<AdbDiscoverySnapshot>(snapshots.takeFirst().at(0));
        QCOMPARE(snapshot.state, AdbDiscoveryState::Ready);
        QVERIFY(snapshot.deviceListSucceeded);
        QCOMPARE(snapshot.devices.size(), 4);
        QVERIFY(snapshot.mdnsQuerySucceeded);
        QCOMPARE(snapshot.mdnsServices.size(), 1);
        QCOMPARE(snapshot.devices.at(0).identity.serial, QStringLiteral("R58M100001A"));
        QVERIFY(!coordinator.isDiscovering());
    }

    void cancellingQueuedDiscoverySuppressesStaleSnapshot() {
        AdbDiscoveryCoordinator coordinator(adbFixturePath());
        QSignalSpy snapshots(&coordinator, &AdbDiscoveryCoordinator::snapshotReady);
        QVERIFY(snapshots.isValid());

        coordinator.refresh();
        coordinator.cancel();
        QTRY_VERIFY_WITH_TIMEOUT(!coordinator.isDiscovering(), 5000);
        QCOMPARE(snapshots.count(), 0);
    }

    void mdnsFailurePreservesSuccessfulDeviceList() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("fail-mdns.flag")));

        AdbDiscoveryCoordinator coordinator(adbPath);
        QSignalSpy snapshots(&coordinator, &AdbDiscoveryCoordinator::snapshotReady);
        coordinator.refresh();
        QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() == 1, 10000);

        const auto snapshot =
            qvariant_cast<AdbDiscoverySnapshot>(snapshots.takeFirst().at(0));
        QCOMPARE(snapshot.state, AdbDiscoveryState::Ready);
        QVERIFY(snapshot.deviceListSucceeded);
        QCOMPARE(snapshot.devices.size(), 4);
        QVERIFY(!snapshot.mdnsQuerySucceeded);
        QVERIFY(!snapshot.diagnostics.isEmpty());
    }

    void deviceListFailureIsNotReportedAsEmptySuccess() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("fail-devices.flag")));

        AdbDiscoveryCoordinator coordinator(adbPath);
        QSignalSpy snapshots(&coordinator, &AdbDiscoveryCoordinator::snapshotReady);
        coordinator.refresh();
        QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() == 1, 10000);

        const auto snapshot =
            qvariant_cast<AdbDiscoverySnapshot>(snapshots.takeFirst().at(0));
        QCOMPARE(snapshot.state, AdbDiscoveryState::Error);
        QVERIFY(!snapshot.deviceListSucceeded);
        QVERIFY(snapshot.devices.isEmpty());
        QVERIFY(snapshot.error.contains(QStringLiteral("exit code 5")));
    }

    void newerRefreshSupersedesActiveGeneration() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("sleep-devices.flag")));

        AdbDiscoveryCoordinator coordinator(adbPath);
        QSignalSpy snapshots(&coordinator, &AdbDiscoveryCoordinator::snapshotReady);
        coordinator.refresh();
        QTest::qWait(100);
        coordinator.refresh();

        QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() == 1, 10000);
        const auto snapshot =
            qvariant_cast<AdbDiscoverySnapshot>(snapshots.takeFirst().at(0));
        QCOMPARE(snapshot.generation, quint64(2));
        QCOMPARE(snapshot.state, AdbDiscoveryState::Ready);
        QVERIFY(!coordinator.isDiscovering());
    }

    void coordinatorShutdownCancelsActiveProcess() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("sleep-devices.flag")));

        QElapsedTimer elapsed;
        elapsed.start();
        {
            AdbDiscoveryCoordinator coordinator(adbPath);
            coordinator.refresh();
            QTest::qWait(100);
        }
        QVERIFY2(elapsed.elapsed() < 3000, "coordinator shutdown did not promptly cancel active ADB work");
    }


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

    void adbResolverBuildsDeterministicCandidateOrder() {
        QProcessEnvironment environment;
        environment.insert(QStringLiteral("ANDROID_SDK_ROOT"), QStringLiteral("C:/Android/Sdk"));
        environment.insert(QStringLiteral("ANDROID_HOME"), QStringLiteral("D:/Android/Sdk"));
#if defined(Q_OS_WIN)
        environment.insert(QStringLiteral("LOCALAPPDATA"),
                            QStringLiteral("C:/Users/Test/AppData/Local"));
#endif
        const auto candidates = AdbBinaryResolver::buildCandidates(
            QStringLiteral("E:/Tools/adb.exe"), environment,
            QStringLiteral("F:/PlatformTools/adb.exe"));

#if defined(Q_OS_WIN)
        QCOMPARE(candidates.size(), 5);
#else
        QCOMPARE(candidates.size(), 4);
#endif
        QCOMPARE(candidates.at(0).source, QStringLiteral("configured"));
        QCOMPARE(candidates.at(1).source, QStringLiteral("ANDROID_SDK_ROOT"));
        QCOMPARE(candidates.at(2).source, QStringLiteral("ANDROID_HOME"));
#if defined(Q_OS_WIN)
        QCOMPARE(candidates.at(3).source, QStringLiteral("LOCALAPPDATA"));
        QCOMPARE(candidates.at(4).source, QStringLiteral("PATH"));
#else
        QCOMPARE(candidates.at(3).source, QStringLiteral("PATH"));
#endif
    }

    void adbResolverDeduplicatesWindowsPathsCaseInsensitively() {
        QProcessEnvironment environment;
        const auto candidates = AdbBinaryResolver::buildCandidates(
            QStringLiteral("C:/Tools/adb.exe"), environment,
            QStringLiteral("c:/tools/ADB.EXE"));
#if defined(Q_OS_WIN)
        QCOMPARE(candidates.size(), 1);
#else
        QCOMPARE(candidates.size(), 2);
#endif
    }

    void adbResolverPrefersConfiguredValidatedBinary() {
        QProcessEnvironment environment;
        const auto resolution = AdbBinaryResolver::resolve(
            adbFixturePath(), environment, helperPath());
        QVERIFY2(resolution.found(),
                 qPrintable(resolution.binary.validationError));
        QCOMPARE(resolution.binary.source, QStringLiteral("configured"));
        QCOMPARE(resolution.binary.executablePath, adbFixturePath());
        QVERIFY(resolution.diagnostics.isEmpty());
    }

    void adbResolverFallsThroughRejectedCandidate() {
        QProcessEnvironment environment;
        const auto resolution = AdbBinaryResolver::resolve(
            helperPath(), environment, adbFixturePath());
        QVERIFY2(resolution.found(),
                 qPrintable(resolution.binary.validationError));
        QCOMPARE(resolution.binary.source, QStringLiteral("PATH"));
        QCOMPARE(resolution.diagnostics.size(), 1);
        QVERIFY(resolution.diagnostics.first().contains(QStringLiteral("configured")));
    }

    void adbResolverReportsWhenAllCandidatesAreInvalid() {
        QProcessEnvironment environment;
        const auto resolution = AdbBinaryResolver::resolve(
            helperPath(), environment, helperPath());
        QVERIFY(!resolution.found());
        QVERIFY(!resolution.binary.validationError.isEmpty());
        QCOMPARE(resolution.diagnostics.size(), 1);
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
    void wirelessPairingCoordinatorRedactsPairingCodeFromResult() {
        AdbWirelessOperationCoordinator coordinator(adbFixturePath());
        QSignalSpy finished(&coordinator,
                            &AdbWirelessOperationCoordinator::operationFinished);
        QVERIFY(finished.isValid());

        const QString pairingCode = QStringLiteral("731942");
        QVERIFY(coordinator.pair(QStringLiteral("192.0.2.55:37123"), pairingCode));
        QTRY_VERIFY_WITH_TIMEOUT(finished.count() == 1, 10000);

        const auto result =
            qvariant_cast<AdbWirelessOperationResult>(finished.takeFirst().at(0));
        QCOMPARE(result.kind, AdbWirelessOperationKind::Pair);
        QCOMPARE(result.state, AdbWirelessOperationState::Succeeded);
        QVERIFY(!result.message.contains(pairingCode));
        QVERIFY(result.message.contains(QStringLiteral("Select an advertised service")));
        QVERIFY(!coordinator.isActive());
    }

    void wirelessOperationCancellationStopsPairCommand() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("sleep-pair.flag")));

        AdbWirelessOperationCoordinator coordinator(adbPath);
        QSignalSpy finished(&coordinator,
                            &AdbWirelessOperationCoordinator::operationFinished);
        QVERIFY(coordinator.pair(QStringLiteral("192.0.2.55:37123"),
                                 QStringLiteral("731942")));
        QTest::qWait(150);
        coordinator.cancel();

        QTRY_VERIFY_WITH_TIMEOUT(finished.count() == 1, 5000);
        const auto result =
            qvariant_cast<AdbWirelessOperationResult>(finished.takeFirst().at(0));
        QCOMPARE(result.state, AdbWirelessOperationState::Cancelled);
        QVERIFY(!result.message.contains(QStringLiteral("731942")));
    }

    void wirelessCoordinatorRejectsConcurrentOperation() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString adbPath = copyAdbFixture(directory);
        QVERIFY(!adbPath.isEmpty());
        QVERIFY(createFixtureFlag(directory, QStringLiteral("sleep-pair.flag")));

        AdbWirelessOperationCoordinator coordinator(adbPath);
        QVERIFY(coordinator.pair(QStringLiteral("192.0.2.55:37123"),
                                 QStringLiteral("731942")));
        QVERIFY(!coordinator.connectService(QStringLiteral("192.0.2.55:37099")));
        coordinator.cancel();
    }

    void appControllerValidatesPairingAndClearsSecretFromStatus() {
        AppController controller(adbFixturePath());
        QVERIFY(!controller.pairWirelessDevice(
            QStringLiteral("192.0.2.55:37123"), QStringLiteral("bad")));
        QCOMPARE(controller.wirelessOperationState(), QStringLiteral("Invalid input"));
        QVERIFY(!controller.wirelessOperationMessage().contains(QStringLiteral("bad")));

        QVERIFY(controller.pairWirelessDevice(
            QStringLiteral("192.0.2.55:37123"), QStringLiteral("731942")));
        QTRY_COMPARE_WITH_TIMEOUT(controller.wirelessOperationState(),
                                  QStringLiteral("Paired"), 10000);
        QVERIFY(!controller.wirelessOperationMessage().contains(QStringLiteral("731942")));
        QTRY_COMPARE_WITH_TIMEOUT(controller.discoveryState(),
                                  QStringLiteral("Ready"), 10000);
    }

    void appControllerConnectsOnlyCurrentAdvertisedConnectService() {
        AppController controller(adbFixturePath());
        AdbDiscoverySnapshot snapshot;
        snapshot.state = AdbDiscoveryState::Ready;
        snapshot.deviceListSucceeded = true;
        snapshot.mdnsQuerySucceeded = true;

        AdbMdnsServiceRecord service;
        service.serviceInstance = QStringLiteral("Pixel_8._adb-tls-connect._tcp.");
        service.serviceType = QStringLiteral("_adb-tls-connect._tcp.");
        service.endpoint = QStringLiteral("192.0.2.50:37099");
        snapshot.mdnsServices.push_back(service);
        QVERIFY(QMetaObject::invokeMethod(
            &controller, "applyDiscoverySnapshot", Qt::DirectConnection,
            Q_ARG(AdbDiscoverySnapshot, snapshot)));

        const bool rejectedUnadvertised =
            !controller.connectWirelessService(QStringLiteral("192.0.2.51:37099"));
        std::fprintf(stderr, "[connect-test] rejected unadvertised=%d state=%s message=%s active=%d\\n",
            rejectedUnadvertised, qPrintable(controller.wirelessOperationState()),
            qPrintable(controller.wirelessOperationMessage()), controller.wirelessOperationActive());
        std::fflush(stderr);
        QVERIFY(rejectedUnadvertised);

        const bool acceptedAdvertised = controller.connectWirelessService(service.endpoint);
        std::fprintf(stderr, "[connect-test] accepted advertised=%d state=%s message=%s active=%d\\n",
            acceptedAdvertised, qPrintable(controller.wirelessOperationState()),
            qPrintable(controller.wirelessOperationMessage()), controller.wirelessOperationActive());
        std::fflush(stderr);
        QVERIFY(acceptedAdvertised);

        QTRY_COMPARE_WITH_TIMEOUT(controller.wirelessOperationState(),
                                  QStringLiteral("Connected"), 10000);
        std::fprintf(stderr, "[connect-test] completed state=%s message=%s active=%d\\n",
            qPrintable(controller.wirelessOperationState()),
            qPrintable(controller.wirelessOperationMessage()), controller.wirelessOperationActive());
        std::fflush(stderr);
        QVERIFY(controller.wirelessOperationMessage().contains(
            QStringLiteral("connection succeeded")));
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

int main(int argc, char *argv[]) {
    std::fputs("[test-main] entered\\n", stderr);
    std::fflush(stderr);
    QCoreApplication application(argc, argv);
    std::fputs("[test-main] QCoreApplication constructed\\n", stderr);
    std::fflush(stderr);
    int failures = 0;
    const QMetaObject *metaObject = &AdbRunnerTest::staticMetaObject;
    for (int index = metaObject->methodOffset(); index < metaObject->methodCount(); ++index) {
        const QMetaMethod method = metaObject->method(index);
        if (method.methodType() != QMetaMethod::Slot)
            continue;
        const QByteArray functionName = method.name();
        if (functionName == "init" || functionName == "cleanup")
            continue;
        AdbRunnerTest testObject;
        char verbosity[] = "-v2";
        char *testArguments[] = { argv[0], verbosity, const_cast<char *>(functionName.constData()) };
        std::fprintf(stderr, "[test-isolated] running %s\\n", functionName.constData());
        std::fflush(stderr);
        const int result = QTest::qExec(&testObject, 3, testArguments);
        std::fprintf(stderr, "[test-isolated] %s returned %d\\n", functionName.constData(), result);
        std::fflush(stderr);
        failures += result;
    }
    std::fprintf(stderr, "[test-main] isolated test failure count %d\\n", failures);
    std::fflush(stderr);
    return failures == 0 ? 0 : 1;
}
#include "AdbRunnerTest.moc"
