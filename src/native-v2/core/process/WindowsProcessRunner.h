#pragma once

#include "AdbCommand.h"
#include "AdbResult.h"

#include <atomic>

class WindowsProcessRunner final {
public:
    [[nodiscard]] static AdbResult run(
        const AdbCommand &command,
        const std::atomic_bool *cancellation);
};
