#pragma once

#include "AdbDiscoverySnapshot.h"

#include <QObject>
#include <QThread>

#include <atomic>
#include <memory>

class AdbDiscoveryWorker;

class AdbDiscoveryCoordinator final : public QObject {
    Q_OBJECT

public:
    explicit AdbDiscoveryCoordinator(const QString &configuredPath = {}, QObject *parent = nullptr);
    ~AdbDiscoveryCoordinator() override;

    [[nodiscard]] bool isDiscovering() const;
    [[nodiscard]] quint64 generation() const;

public slots:
    void refresh();
    void cancel();

signals:
    void discoveringChanged(bool discovering);
    void snapshotReady(const AdbDiscoverySnapshot &snapshot);

private slots:
    void handleWorkerFinished(const AdbDiscoverySnapshot &snapshot);

private:
    struct Request {
        quint64 generation = 0;
        std::shared_ptr<std::atomic_bool> cancellation;
    };

    void startRequest(const Request &request);

    QThread m_thread;
    AdbDiscoveryWorker *m_worker = nullptr;
    std::shared_ptr<std::atomic_bool> m_activeCancellation;
    Request m_pending;
    quint64 m_generation = 0;
    bool m_active = false;
    QString m_configuredPath;
};
