#pragma once

#include <QtGlobal>

#if defined(Q_OS_WIN)
#  include <windows.h>
#endif

class WindowsJob final {
public:
    WindowsJob() = default;
    ~WindowsJob();

    WindowsJob(const WindowsJob &) = delete;
    WindowsJob &operator=(const WindowsJob &) = delete;

    [[nodiscard]] bool attach(qint64 processId);
    [[nodiscard]] bool isAttached() const;
    void terminate(unsigned int exitCode = 1);

private:
#if defined(Q_OS_WIN)
    HANDLE jobHandle_ = nullptr;
#endif
    bool attached_ = false;
};
