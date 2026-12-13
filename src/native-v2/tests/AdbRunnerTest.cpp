#if defined(_WIN32)
#  define NOMINMAX
#endif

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
