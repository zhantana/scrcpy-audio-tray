#include "WindowsJob.h"

#if defined(Q_OS_WIN)
#  include <windows.h>
#endif

WindowsJob::~WindowsJob() {
#if defined(Q_OS_WIN)
    if (jobHandle_ != nullptr) {
        CloseHandle(jobHandle_);
        jobHandle_ = nullptr;
    }
#endif
}

bool WindowsJob::attach(qint64 processId) {
#if defined(Q_OS_WIN)
    if (processId <= 0 || attached_) {
        return false;
    }

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job == nullptr) {
        return false;
    }

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation,
                                 &limits, sizeof(limits))) {
        CloseHandle(job);
        return false;
    }

    HANDLE process = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE
                                     | PROCESS_QUERY_LIMITED_INFORMATION,
                                 FALSE, static_cast<DWORD>(processId));
    if (process == nullptr) {
        CloseHandle(job);
        return false;
    }

    const BOOL assigned = AssignProcessToJobObject(job, process);
    CloseHandle(process);
    if (!assigned) {
        CloseHandle(job);
        return false;
    }

    jobHandle_ = job;
    attached_ = true;
    return true;
#else
    Q_UNUSED(processId);
    return false;
#endif
}

bool WindowsJob::isAttached() const {
    return attached_;
}

void WindowsJob::terminate(unsigned int exitCode) {
#if defined(Q_OS_WIN)
    if (jobHandle_ != nullptr) {
        TerminateJobObject(jobHandle_, exitCode);
    }
#else
    Q_UNUSED(exitCode);
#endif
}
