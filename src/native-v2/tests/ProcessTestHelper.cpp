#include <QCoreApplication>
#include <QByteArray>
#include <QTextStream>
#include <QProcess>
#include <QThread>

#include <cstdio>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();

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
        qint64 childPid = 0;
        const bool started = QProcess::startDetached(
            QCoreApplication::applicationFilePath(),
            {QStringLiteral("--sleep-ms"), QStringLiteral("60000")},
            QString(), &childPid);
        if (!started) return 4;
        QTextStream out(stdout);
        out << childPid << Qt::endl;
        QThread::msleep(60000);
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
