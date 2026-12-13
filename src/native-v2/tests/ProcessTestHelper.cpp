#if defined(_WIN32)
#  define NOMINMAX
#  include <windows.h>
#endif

#include <QCoreApplication>
#include <QByteArray>
#include <QTextStream>
#include <QProcess>
#include <QFileInfo>
#include <QDir>
#include <QThread>

#include <cstdio>

namespace {
bool hasFixtureFlag(const QString &flag) {
    const QFileInfo executable(QCoreApplication::applicationFilePath());
    return QFileInfo(executable.dir(), flag).exists();
}
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();

    if (args.size() >= 2 && args.at(1) == QStringLiteral("--version")) {
        QTextStream out(stdout);
        out << "Android Debug Bridge version 1.0.41" << Qt::endl;
        out << "Version 35.0.2-12147458" << Qt::endl;
        out << "Installed as " << QCoreApplication::applicationFilePath() << Qt::endl;
        return 0;
    }

    if (args.size() >= 3 && args.at(1) == QStringLiteral("devices")
        && args.at(2) == QStringLiteral("-l")) {
        if (hasFixtureFlag(QStringLiteral("sleep-devices.flag")))
            QThread::msleep(1500);
        if (hasFixtureFlag(QStringLiteral("fail-devices.flag"))) {
            QTextStream err(stderr);
            err << "fixture devices failure" << Qt::endl;
            return 5;
        }
        QTextStream out(stdout);
        out << "List of devices attached" << Qt::endl;
        out << "R58M100001A device product:panther model:Pixel_7 device:panther transport_id:4 usb:1-1" << Qt::endl;
        out << "R58M100002B device product:panther model:Pixel_7 device:panther transport_id:7 usb:1-2" << Qt::endl;
        out << "192.0.2.40:5555 offline product:panther model:Pixel_7 device:panther transport_id:8" << Qt::endl;
        out << "emulator-5554 unauthorized model:Pixel_7 transport_id:9" << Qt::endl;
        return 0;
    }

    if (args.size() >= 3 && args.at(1) == QStringLiteral("mdns")
        && args.at(2) == QStringLiteral("services")) {
        if (hasFixtureFlag(QStringLiteral("fail-mdns.flag"))) {
            QTextStream err(stderr);
            err << "fixture mDNS failure" << Qt::endl;
            return 6;
        }
        QTextStream out(stdout);
        out << "List of discovered mdns services" << Qt::endl;
        out << "Pixel_8._adb-tls-connect._tcp. _adb-tls-connect._tcp. 192.0.2.50:37099" << Qt::endl;
        return 0;
    }

    if (args.size() >= 2 && args.at(1) == QStringLiteral("start-server")) {
        QTextStream out(stdout);
        out << "already running" << Qt::endl;
        return 0;
    }

    if (args.size() >= 2 && args.at(1) == QStringLiteral("pair")
        && hasFixtureFlag(QStringLiteral("sleep-pair.flag"))) {
        QThread::msleep(2000);
    }

    if (args.size() >= 2 && args.at(1) == QStringLiteral("connect")
        && hasFixtureFlag(QStringLiteral("sleep-connect.flag"))) {
        QThread::msleep(2000);
    }

    if (args.size() >= 2 && (args.at(1) == QStringLiteral("connect")
        || args.at(1) == QStringLiteral("pair")
        || args.at(1) == QStringLiteral("disconnect")
        || args.at(1) == QStringLiteral("-s"))) {
        QTextStream out(stdout);
        for (qsizetype i = 1; i < args.size(); ++i)
            out << args.at(i) << Qt::endl;
        return 0;
    }

    if (args.size() >= 2 && args.at(1) == QStringLiteral("--echo-args")) {
        QTextStream out(stdout);
        for (qsizetype i = 2; i < args.size(); ++i) {
            out << args.at(i) << Qt::endl;
        }
        return 0;
    }

    if (args.size() >= 3 && args.at(1) == QStringLiteral("--flood")) {
        bool ok = false;
        const int count = args.at(2).toInt(&ok);
        if (!ok || count < 0) {
            return 2;
        }
        const QByteArray out(count, 'O');
        const QByteArray err(count, 'E');
        fwrite(out.constData(), 1, static_cast<size_t>(out.size()), stdout);
        fflush(stdout);
        fwrite(err.constData(), 1, static_cast<size_t>(err.size()), stderr);
        fflush(stderr);
        return 0;
    }


    if (args.size() >= 2 && args.at(1) == QStringLiteral("--spawn-child")) {
#if defined(Q_OS_WIN)
        // Match the Windows ADB server launcher: do not let the detached
        // persistent child inherit this invocation's captured output pipes.
        const DWORD streams[] = {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE};
        for (const DWORD stream : streams) {
            const HANDLE handle = GetStdHandle(stream);
            if (!handle || handle == INVALID_HANDLE_VALUE
                || !SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0))
                return 5;
        }
#endif
        qint64 childPid = 0;
        const bool started = QProcess::startDetached(
            QCoreApplication::applicationFilePath(),
            {QStringLiteral("--sleep-ms"), QStringLiteral("10000")},
            QString(), &childPid);
        if (!started) return 4;
        QTextStream out(stdout);
        out << childPid << Qt::endl;
        QThread::msleep(10000);
        return 0;
    }

    if (args.size() >= 3 && args.at(1) == QStringLiteral("--sleep-ms")) {
        bool ok = false;
        const int milliseconds = args.at(2).toInt(&ok);
        if (!ok || milliseconds < 0) {
            return 2;
        }
        QThread::msleep(static_cast<unsigned long>(milliseconds));
        return 0;
    }

    return 3;
}
