#define NOMINMAX
#include "WindowsProcessRunner.h"

#if defined(Q_OS_WIN)
#  include <windows.h>

#  include <algorithm>
#  include <functional>
#  include <mutex>
#  include <thread>
#  include <vector>

namespace {
class UniqueHandle final {
public:
    UniqueHandle() = default;
    explicit UniqueHandle(HANDLE value) : value_(value) {}
    ~UniqueHandle() { reset(); }
    UniqueHandle(const UniqueHandle &) = delete;
    UniqueHandle &operator=(const UniqueHandle &) = delete;
    UniqueHandle(UniqueHandle &&other) noexcept : value_(other.release()) {}
    UniqueHandle &operator=(UniqueHandle &&other) noexcept {
        if (this != &other) reset(other.release());
        return *this;
    }
    HANDLE get() const { return value_; }
    HANDLE release() {
        HANDLE value = value_;
        value_ = nullptr;
        return value;
    }
    void reset(HANDLE value = nullptr) {
        if (value_ && value_ != INVALID_HANDLE_VALUE) CloseHandle(value_);
        value_ = value;
    }
    explicit operator bool() const {
        return value_ && value_ != INVALID_HANDLE_VALUE;
    }
private:
    HANDLE value_ = nullptr;
};

QString winError(DWORD code) {
    wchar_t *message = nullptr;
    const DWORD size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
            | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, 0, reinterpret_cast<wchar_t *>(&message), 0, nullptr);
    const QString text = size && message
        ? QString::fromWCharArray(message, static_cast<qsizetype>(size)).trimmed()
        : QStringLiteral("Win32 error %1").arg(code);
    if (message) LocalFree(message);
    return text;
}

QString quoteWindowsArgument(const QString &argument) {
    if (!argument.isEmpty()
        && !argument.contains(QLatin1Char(' '))
        && !argument.contains(QLatin1Char('\t'))
        && !argument.contains(QLatin1Char('"'))) {
        return argument;
    }

    QString quoted;
    quoted.reserve(argument.size() + 2);
    quoted += QLatin1Char('"');
    qsizetype slashes = 0;
    for (const QChar ch : argument) {
        if (ch == QLatin1Char('\\')) {
            ++slashes;
            continue;
        }
        if (ch == QLatin1Char('"')) {
            quoted += QString(slashes * 2 + 1, QLatin1Char('\\'));
            quoted += ch;
        } else {
            quoted += QString(slashes, QLatin1Char('\\'));
            quoted += ch;
        }
        slashes = 0;
    }
    quoted += QString(slashes * 2, QLatin1Char('\\'));
    quoted += QLatin1Char('"');
    return quoted;
}

QString buildCommandLine(const AdbCommand &command) {
    QStringList parts;
    parts.reserve(command.arguments.size() + 1);
    parts.push_back(quoteWindowsArgument(command.executablePath));
    for (const QString &argument : command.arguments)
        parts.push_back(quoteWindowsArgument(argument));
    return parts.join(QLatin1Char(' '));
}

QByteArray makeEnvironmentBlock(const QProcessEnvironment &environment) {
    QStringList entries = environment.toStringList();
    std::sort(entries.begin(), entries.end(),
              [](const QString &a, const QString &b) {
                  return QString::compare(a, b, Qt::CaseInsensitive) < 0;
              });
    QString joined = entries.join(QChar(u'\0'));
    joined += QChar(u'\0');
    joined += QChar(u'\0');
    if (joined.isEmpty()) return QByteArray(2 * sizeof(wchar_t), '\0');
    return QByteArray(reinterpret_cast<const char *>(joined.utf16()),
                      joined.size() * static_cast<qsizetype>(sizeof(wchar_t)));
}

struct Capture {
    QByteArray bytes;
    bool truncated = false;
};

void drainPipe(HANDLE pipe, qsizetype limit, Capture &capture,
               std::mutex &mutex) {
    char buffer[16384];
    DWORD read = 0;
    while (ReadFile(pipe, buffer, sizeof(buffer), &read, nullptr) && read > 0) {
        std::lock_guard<std::mutex> lock(mutex);
        const qsizetype available = std::max<qsizetype>(0, limit - capture.bytes.size());
        const qsizetype accepted = std::min<qsizetype>(
            available, static_cast<qsizetype>(read));
        if (accepted > 0) capture.bytes.append(buffer, accepted);
        if (accepted < static_cast<qsizetype>(read)) capture.truncated = true;
    }
}
} // namespace

AdbResult WindowsProcessRunner::run(
    const AdbCommand &command, const std::atomic_bool *cancellation) {
    AdbResult result;
    const ULONGLONG startedAt = GetTickCount64();

    if (command.executablePath.trimmed().isEmpty()
        || command.startupTimeoutMs <= 0 || command.timeoutMs <= 0
        || command.maxStdoutBytes < 0 || command.maxStderrBytes < 0) {
        result.errorString = QStringLiteral("Invalid process command or limits");
        return result;
    }

    SECURITY_ATTRIBUTES inheritable{};
    inheritable.nLength = sizeof(inheritable);
    inheritable.bInheritHandle = TRUE;

    HANDLE rawStdoutRead = nullptr, rawStdoutWrite = nullptr;
    HANDLE rawStderrRead = nullptr, rawStderrWrite = nullptr;
    if (!CreatePipe(&rawStdoutRead, &rawStdoutWrite, &inheritable, 0)
        || !CreatePipe(&rawStderrRead, &rawStderrWrite, &inheritable, 0)) {
        const DWORD error = GetLastError();
        if (rawStdoutRead) CloseHandle(rawStdoutRead);
        if (rawStdoutWrite) CloseHandle(rawStdoutWrite);
        if (rawStderrRead) CloseHandle(rawStderrRead);
        if (rawStderrWrite) CloseHandle(rawStderrWrite);
        result.errorString = winError(error);
        return result;
    }
    UniqueHandle stdoutRead(rawStdoutRead), stdoutWrite(rawStdoutWrite);
    UniqueHandle stderrRead(rawStderrRead), stderrWrite(rawStderrWrite);
    if (!SetHandleInformation(stdoutRead.get(), HANDLE_FLAG_INHERIT, 0)
        || !SetHandleInformation(stderrRead.get(), HANDLE_FLAG_INHERIT, 0)) {
        result.errorString = winError(GetLastError());
        return result;
    }

    UniqueHandle stdinHandle(CreateFileW(
        L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!stdinHandle) {
        result.errorString = winError(GetLastError());
        return result;
    }

    SIZE_T attributeBytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeBytes);
    std::vector<unsigned char> attributeStorage(attributeBytes);
    auto *attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(
        attributeStorage.data());
    if (!InitializeProcThreadAttributeList(attributes, 1, 0, &attributeBytes)) {
        result.errorString = winError(GetLastError());
        return result;
    }
    struct AttributeCleanup {
        LPPROC_THREAD_ATTRIBUTE_LIST value;
        ~AttributeCleanup() { DeleteProcThreadAttributeList(value); }
    } attributeCleanup{attributes};

    HANDLE inheritedHandles[] = {
        stdinHandle.get(), stdoutWrite.get(), stderrWrite.get()
    };
    if (!UpdateProcThreadAttribute(
            attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            inheritedHandles, sizeof(inheritedHandles), nullptr, nullptr)) {
        result.errorString = winError(GetLastError());
        return result;
    }

    UniqueHandle job;
    if (command.processTreePolicy == ProcessTreePolicy::TerminateTree) {
        job.reset(CreateJobObjectW(nullptr, nullptr));
        if (!job) {
            result.errorString = winError(GetLastError());
            return result;
        }
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation,
                                     &limits, sizeof(limits))) {
            result.errorString = winError(GetLastError());
            return result;
        }
    }

    QString commandLine = buildCommandLine(command);
    std::vector<wchar_t> mutableCommandLine(
        reinterpret_cast<const wchar_t *>(commandLine.utf16()),
        reinterpret_cast<const wchar_t *>(commandLine.utf16()) + commandLine.size() + 1);
    QByteArray environmentBytes = makeEnvironmentBlock(command.environment);
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = stdinHandle.get();
    startup.StartupInfo.hStdOutput = stdoutWrite.get();
    startup.StartupInfo.hStdError = stderrWrite.get();
    startup.lpAttributeList = attributes;

    const QString workingDirectory = command.workingDirectory;
    PROCESS_INFORMATION processInfo{};
    const DWORD flags = CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT
        | CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW;
    const BOOL created = CreateProcessW(
        reinterpret_cast<LPCWSTR>(command.executablePath.utf16()),
        mutableCommandLine.data(), nullptr, nullptr, TRUE, flags,
        environmentBytes.data(),
        workingDirectory.isEmpty()
            ? nullptr : reinterpret_cast<LPCWSTR>(workingDirectory.utf16()),
        &startup.StartupInfo, &processInfo);
    if (!created) {
        result.errorString = winError(GetLastError());
        return result;
    }
    UniqueHandle process(processInfo.hProcess);
    UniqueHandle thread(processInfo.hThread);

    if (GetTickCount64() - startedAt
        > static_cast<ULONGLONG>(command.startupTimeoutMs)) {
        TerminateProcess(process.get(), 1);
        WaitForSingleObject(process.get(), INFINITE);
        result.timedOut = true;
        result.errorString = QStringLiteral("Process creation exceeded startup timeout");
        result.elapsedMs = static_cast<qint64>(GetTickCount64() - startedAt);
        return result;
    }

    if (job) {
        if (!AssignProcessToJobObject(job.get(), process.get())) {
            const DWORD error = GetLastError();
            TerminateProcess(process.get(), 1);
            WaitForSingleObject(process.get(), INFINITE);
            result.errorString = QStringLiteral("Unable to contain process in Job Object: ")
                + winError(error);
            result.elapsedMs = static_cast<qint64>(GetTickCount64() - startedAt);
            return result;
        }
        result.processTreeContained = true;
    }

    stdoutWrite.reset();
    stderrWrite.reset();
    stdinHandle.reset();

    if (ResumeThread(thread.get()) == static_cast<DWORD>(-1)) {
        const DWORD error = GetLastError();
        if (job) TerminateJobObject(job.get(), 1);
        else TerminateProcess(process.get(), 1);
        WaitForSingleObject(process.get(), INFINITE);
        result.errorString = QStringLiteral("Unable to resume contained process: ")
            + winError(error);
        result.elapsedMs = static_cast<qint64>(GetTickCount64() - startedAt);
        return result;
    }
    thread.reset();
    result.started = true;
    result.persistentChildrenMayOutlive =
        command.processTreePolicy == ProcessTreePolicy::PreservePersistentChildren;

    Capture stdoutCapture, stderrCapture;
    std::mutex stdoutMutex, stderrMutex;
    std::thread stdoutReader(drainPipe, stdoutRead.get(),
                             command.maxStdoutBytes,
                             std::ref(stdoutCapture), std::ref(stdoutMutex));
    std::thread stderrReader(drainPipe, stderrRead.get(),
                             command.maxStderrBytes,
                             std::ref(stderrCapture), std::ref(stderrMutex));

    const ULONGLONG runStartedAt = GetTickCount64();
    for (;;) {
        const DWORD wait = WaitForSingleObject(process.get(), 10);
        if (wait == WAIT_OBJECT_0) break;
        if (wait == WAIT_FAILED) {
            result.errorString = winError(GetLastError());
            if (job) {
                if (!TerminateJobObject(job.get(), 1))
                    TerminateProcess(process.get(), 1);
            } else {
                TerminateProcess(process.get(), 1);
            }
            break;
        }
        if (cancellation && cancellation->load(std::memory_order_relaxed)) {
            result.cancelled = true;
            if (job) {
                if (!TerminateJobObject(job.get(), 1))
                    TerminateProcess(process.get(), 1);
            } else {
                TerminateProcess(process.get(), 1);
            }
            break;
        }
        if (GetTickCount64() - runStartedAt
            >= static_cast<ULONGLONG>(command.timeoutMs)) {
            result.timedOut = true;
            if (job) {
                if (!TerminateJobObject(job.get(), 1))
                    TerminateProcess(process.get(), 1);
            } else {
                TerminateProcess(process.get(), 1);
            }
            break;
        }
    }

    WaitForSingleObject(process.get(), INFINITE);
    DWORD exitCode = 1;
    if (GetExitCodeProcess(process.get(), &exitCode))
        result.exitCode = static_cast<int>(exitCode);
    result.exitStatus = QProcess::NormalExit;

    // In TerminateTree mode, closing the kill-on-close job also terminates
    // descendants. PreservePersistentChildren intentionally leaves them alone.
    job.reset();
    stdoutReader.join();
    stderrReader.join();
    {
        std::lock_guard<std::mutex> outLock(stdoutMutex);
        result.standardOutput = stdoutCapture.bytes;
        result.outputTruncated = stdoutCapture.truncated;
    }
    {
        std::lock_guard<std::mutex> errLock(stderrMutex);
        result.standardError = stderrCapture.bytes;
        result.outputTruncated = result.outputTruncated || stderrCapture.truncated;
    }
    result.elapsedMs = static_cast<qint64>(GetTickCount64() - startedAt);
    return result;
}
#else
AdbResult WindowsProcessRunner::run(
    const AdbCommand &, const std::atomic_bool *) {
    AdbResult result;
    result.errorString = QStringLiteral("Windows process backend is unavailable");
    return result;
}
#endif
