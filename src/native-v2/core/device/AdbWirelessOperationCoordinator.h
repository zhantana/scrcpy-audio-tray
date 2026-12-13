#pragma once

#include "AdbWirelessOperationResult.h"

#include <QObject>
#include <QThread>

#include <atomic>
#include <memory>

class AdbWirelessOperationWorker;

class AdbWirelessOperationCoordinator final : public QObject {
    Q_OBJECT

public:
    explicit AdbWirelessOperationCoordinator(
        const QString &configuredPath = {}, QObject *parent = nullptr);
    ~AdbWirelessOperationCoordinator() override;

    [[nodiscard]] bool isActive() const;
    bool pair(const QString &endpoint, const QString &pairingCode);
    bool connect(const QString &endpoint);

public slots:
    void cancel();

signals:
    void activeChanged(bool active);
    void operationFinished(const AdbWirelessOperationResult &result);

private slots:
    void handleWorkerFinished(const AdbWirelessOperationResult &result);

private:
    struct Request {
        quint64 generation = 0;
        AdbWirelessOperationKind kind = AdbWirelessOperationKind::Pair;
        QString endpoint;
        QString pairingCode;
        std::shared_ptr<std::atomic_bool> cancellation;
    };

    bool submit(Request request);

    QThread m_thread;
    AdbWirelessOperationWorker *m_worker = nullptr;
    std::shared_ptr<std::atomic_bool> m_activeCancellation;
    QString m_configuredPath;
    quint64 m_generation = 0;
    bool m_active = false;
};
