#include "AdbRunner.h"

#include <QCoreApplication>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <thread>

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
    void argumentBoundariesRemainLiteral() {
        AdbCommand command;
        command.executablePath = helperPath();
        command.arguments = {QStringLiteral("--echo-args"),
                             QStringLiteral("argument with spaces"),
                             QStringLiteral("&"),
                             QStringLiteral("quote\"value")};

        const AdbResult result = AdbRunner{}.run(command);
        QVERIFY2(result.succeeded(), qPrintable(result.errorString));
        QByteArray normalizedOutput = result.standardOutput;
        normalizedOutput.replace("\r\n", "\n");
        QCOMPARE(normalizedOutput,
                 QByteArray("argument with spaces\n&\nquote\"value\n"));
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
        QVERIFY(result.cancelled);
        QVERIFY(!result.succeeded());
    }
};

QTEST_GUILESS_MAIN(AdbRunnerTest)
#include "AdbRunnerTest.moc"
