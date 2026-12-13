#include "AdbWirelessOperationCoordinator.h"

#include "AdbBinaryResolver.h"
#include "AdbClient.h"

#include <QMetaObject>
#include <utility>

class AdbWirelessOperationWorker final : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;

    AdbWirelessOperationResult execute(
        AdbWirelessOperationRequest request,
        const QString &configuredPath) const {
        AdbWirelessOperationResult result;
        result.generation = request.generation;
        result.kind = request.kind;

        const auto clearPairingCode = [&request] {
            request.pairingCode.fill(QChar(0));
            request.pairingCode.clear();
        };
        const auto finish = [&result] {
            result.completedAt = QDateTime::currentDateTimeUtc();
        };
        const auto cancelled = [&request] {
            return request.cancellation
                && request.cancellation->load(std::memory_order_relaxed);
        };

        if (cancelled()) {
            result.state = AdbWirelessOperationState::Cancelled;
            result.message = QStringLiteral("Wireless operation cancelled");
            clearPairingCode();
            finish();
            return result;
        }

        const AdbBinaryResolution resolution = AdbBinaryResolver::resolve(
            configuredPath, QProcessEnvironment::systemEnvironment(),
            {}, AdbRunner{}, request.cancellation.get());
        if (cancelled()) {
            result.state = AdbWirelessOperationState::Cancelled;
            result.message = QStringLiteral("Wireless operation cancelled");
            finish();
            return result;
        }
        if (!resolution.found()) {
            result.state = AdbWirelessOperationState::Failed;
            result.message = QStringLiteral("ADB executable is unavailable");
            finish();
            request.pairingCode.fill(QChar(u'\0'));
            request.pairingCode.clear();
            return result;
        }

        const AdbClient client(resolution.binary);
        AdbResult commandResult;
        if (request.kind == AdbWirelessOperationKind::Pair) {
            commandResult = client.pair(
                request.endpoint, request.pairingCode, request.cancellation.get());
            request.pairingCode.fill(QChar(u'\0'));
            request.pairingCode.clear();
        } else {
            commandResult = client.connect(request.endpoint, request.cancellation.get());
        }

        if (cancelled() || commandResult.cancelled) {
            result.state = AdbWirelessOperationState::Cancelled;
            result.message = QStringLiteral("Wireless operation cancelled");
        } else if (commandResult.succeeded()) {
            result.state = AdbWirelessOperationState::Succeeded;
            result.message = request.kind == AdbWirelessOperationKind::Pair
                ? QStringLiteral("Pairing succeeded. Select an advertised service to connect.")
                : QStringLiteral("ADB connection succeeded. Refreshing device state.");
        } else {
            result.state = AdbWirelessOperationState::Failed;
            result.message = request.kind == AdbWirelessOperationKind::Pair
                ? QStringLiteral("ADB pairing failed. Check the pairing endpoint, code and phone prompt.")
                : QStringLiteral("ADB connection failed. Check the advertised service and phone state.");
        }
        finish();
        return result;
    }

signals:
    void finished(const AdbWirelessOperationResult &result);
};

AdbWirelessOperationCoordinator::AdbWirelessOperationCoordinator(
    const QString &configuredPath, QObject *parent)
    : QObject(parent),
      m_worker(new AdbWirelessOperationWorker),
      m_configuredPath(configuredPath) {
    qRegisterMetaType<AdbWirelessOperationResult>();
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &AdbWirelessOperationWorker::finished,
            this, &AdbWirelessOperationCoordinator::handleWorkerFinished,
            Qt::QueuedConnection);
    m_thread.setObjectName(QStringLiteral("adb-wireless-operation"));
    m_thread.start();
}

AdbWirelessOperationCoordinator::~AdbWirelessOperationCoordinator() {
    cancel();
    m_thread.quit();
    m_thread.wait();
}

bool AdbWirelessOperationCoordinator::isActive() const {
    return m_active;
}

bool AdbWirelessOperationCoordinator::pair(
    const QString &endpoint, const QString &pairingCode) {
    AdbWirelessOperationRequest request;
    request.kind = AdbWirelessOperationKind::Pair;
    request.endpoint = endpoint;
    request.pairingCode = pairingCode;
    return submit(std::move(request));
}

bool AdbWirelessOperationCoordinator::connect(const QString &endpoint) {
    AdbWirelessOperationRequest request;
    request.kind = AdbWirelessOperationKind::Connect;
    request.endpoint = endpoint;
    return submit(std::move(request));
}

bool AdbWirelessOperationCoordinator::submit(AdbWirelessOperationRequest request) {
    if (m_active) {
        request.pairingCode.fill(QChar(u'\0'));
        request.pairingCode.clear();
        return false;
    }

    request.generation = ++m_generation;
    request.cancellation = std::make_shared<std::atomic_bool>(false);
    m_activeCancellation = request.cancellation;
    m_active = true;
    emit activeChanged(true);

    AdbWirelessOperationWorker *worker = m_worker;
    const QString configuredPath = m_configuredPath;
    QMetaObject::invokeMethod(worker,
        [worker, request = std::move(request), configuredPath]() mutable {
            const AdbWirelessOperationResult result =
                worker->execute(std::move(request), configuredPath);
            emit worker->finished(result);
        }, Qt::QueuedConnection);
    return true;
}

void AdbWirelessOperationCoordinator::cancel() {
    if (m_activeCancellation)
        m_activeCancellation->store(true, std::memory_order_relaxed);
}

void AdbWirelessOperationCoordinator::handleWorkerFinished(
    const AdbWirelessOperationResult &result) {
    if (result.generation != m_generation)
        return;
    m_active = false;
    m_activeCancellation.reset();
    emit operationFinished(result);
    emit activeChanged(false);
}

#include "AdbWirelessOperationCoordinator.moc"
