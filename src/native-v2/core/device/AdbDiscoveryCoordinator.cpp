#include "AdbDiscoveryCoordinator.h"

#include "AdbBinaryResolver.h"
#include "AdbClient.h"
#include "AdbDeviceParser.h"

#include <QMetaObject>

class AdbDiscoveryWorker final : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;

    AdbDiscoverySnapshot discover(
        quint64 generation,
        const QString &configuredPath,
        const std::shared_ptr<std::atomic_bool> &cancellation) const {
        AdbDiscoverySnapshot snapshot;
        snapshot.generation = generation;
        snapshot.state = AdbDiscoveryState::Discovering;

        const auto cancelled = [&] {
            return cancellation->load(std::memory_order_relaxed);
        };
        const auto finish = [&snapshot] {
            snapshot.completedAt = QDateTime::currentDateTimeUtc();
        };

        if (cancelled()) {
            snapshot.state = AdbDiscoveryState::Cancelled;
            snapshot.error = QStringLiteral("Discovery cancelled");
            finish();
            return snapshot;
        }

        const AdbBinaryResolution resolution = AdbBinaryResolver::resolve(
            configuredPath, QProcessEnvironment::systemEnvironment(), {}, AdbRunner{}, cancellation.get());
        snapshot.diagnostics.append(resolution.diagnostics);
        if (cancelled()) {
            snapshot.state = AdbDiscoveryState::Cancelled;
            snapshot.error = QStringLiteral("Discovery cancelled");
            finish();
            return snapshot;
        }
        if (!resolution.found()) {
            snapshot.state = AdbDiscoveryState::Error;
            snapshot.error = resolution.binary.validationError;
            finish();
            return snapshot;
        }

        snapshot.binary = resolution.binary;
        const AdbClient client(snapshot.binary);
        if (!client.isReady()) {
            snapshot.state = AdbDiscoveryState::Error;
            snapshot.error = client.errorString();
            finish();
            return snapshot;
        }

        const AdbResult deviceResult = client.devices(cancellation.get());
        if (cancelled() || deviceResult.cancelled) {
            snapshot.state = AdbDiscoveryState::Cancelled;
            snapshot.error = QStringLiteral("Discovery cancelled");
            finish();
            return snapshot;
        }
        if (!deviceResult.succeeded()) {
            snapshot.state = AdbDiscoveryState::Error;
            snapshot.error = deviceResult.errorString.isEmpty()
                ? QStringLiteral("ADB devices query failed with exit code %1").arg(deviceResult.exitCode)
                : deviceResult.errorString;
            finish();
            return snapshot;
        }

        snapshot.deviceListSucceeded = true;
        const AdbDevicesParseResult devices =
            AdbDeviceParser::parseDevices(deviceResult.standardOutput);
        snapshot.devices = devices.devices;
        for (const auto &diagnostic : devices.diagnostics) {
            snapshot.diagnostics.push_back(
                QStringLiteral("devices line %1: %2").arg(diagnostic.lineNumber).arg(diagnostic.message));
        }

        const AdbResult mdnsResult = client.mdnsServices(cancellation.get());
        if (cancelled() || mdnsResult.cancelled) {
            snapshot.state = AdbDiscoveryState::Cancelled;
            snapshot.error = QStringLiteral("Discovery cancelled");
            finish();
            return snapshot;
        }
        if (mdnsResult.succeeded()) {
            snapshot.mdnsQuerySucceeded = true;
            const AdbMdnsParseResult mdns =
                AdbDeviceParser::parseMdnsServices(mdnsResult.standardOutput);
            snapshot.mdnsServices = mdns.services;
            for (const auto &diagnostic : mdns.diagnostics) {
                snapshot.diagnostics.push_back(
                    QStringLiteral("mDNS line %1: %2").arg(diagnostic.lineNumber).arg(diagnostic.message));
            }
        } else {
            const QString message = mdnsResult.errorString.isEmpty()
                ? QStringLiteral("ADB mDNS query failed with exit code %1").arg(mdnsResult.exitCode)
                : mdnsResult.errorString;
            snapshot.diagnostics.push_back(message);
        }

        snapshot.state = AdbDiscoveryState::Ready;
        finish();
        return snapshot;
    }

signals:
    void finished(const AdbDiscoverySnapshot &snapshot);
};

AdbDiscoveryCoordinator::AdbDiscoveryCoordinator(
    const QString &configuredPath, QObject *parent)
    : QObject(parent),
      m_worker(new AdbDiscoveryWorker),
      m_configuredPath(configuredPath) {
    qRegisterMetaType<AdbDiscoverySnapshot>();
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &AdbDiscoveryWorker::finished,
            this, &AdbDiscoveryCoordinator::handleWorkerFinished,
            Qt::QueuedConnection);
    m_thread.setObjectName(QStringLiteral("adb-discovery"));
    m_thread.start();
}

AdbDiscoveryCoordinator::~AdbDiscoveryCoordinator() {
    cancel();
    m_pending = {};
    m_thread.quit();
    m_thread.wait();
}

bool AdbDiscoveryCoordinator::isDiscovering() const {
    return m_active || m_pending.generation != 0;
}

quint64 AdbDiscoveryCoordinator::generation() const {
    return m_generation;
}

void AdbDiscoveryCoordinator::refresh() {
    ++m_generation;
    Request request;
    request.generation = m_generation;
    request.cancellation = std::make_shared<std::atomic_bool>(false);

    if (m_active) {
        if (m_activeCancellation)
            m_activeCancellation->store(true, std::memory_order_relaxed);
        if (m_pending.cancellation)
            m_pending.cancellation->store(true, std::memory_order_relaxed);
        m_pending = request;
        return;
    }

    emit discoveringChanged(true);
    startRequest(request);
}

void AdbDiscoveryCoordinator::cancel() {
    ++m_generation;
    if (m_activeCancellation)
        m_activeCancellation->store(true, std::memory_order_relaxed);
    if (m_pending.cancellation)
        m_pending.cancellation->store(true, std::memory_order_relaxed);
    m_pending = {};
    if (!m_active)
        emit discoveringChanged(false);
}

void AdbDiscoveryCoordinator::startRequest(const Request &request) {
    m_active = true;
    m_activeCancellation = request.cancellation;
    AdbDiscoveryWorker *worker = m_worker;
    const QString configuredPath = m_configuredPath;
    QMetaObject::invokeMethod(worker, [worker, request, configuredPath] {
        const AdbDiscoverySnapshot snapshot =
            worker->discover(request.generation, configuredPath, request.cancellation);
        emit worker->finished(snapshot);
    }, Qt::QueuedConnection);
}

void AdbDiscoveryCoordinator::handleWorkerFinished(
    const AdbDiscoverySnapshot &snapshot) {
    m_active = false;
    m_activeCancellation.reset();

    if (snapshot.generation == m_generation
        && snapshot.state != AdbDiscoveryState::Cancelled) {
        emit snapshotReady(snapshot);
    }

    if (m_pending.generation != 0) {
        const Request next = m_pending;
        m_pending = {};
        startRequest(next);
        return;
    }

    emit discoveringChanged(false);
}

#include "AdbDiscoveryCoordinator.moc"
