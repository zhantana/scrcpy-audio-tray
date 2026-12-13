#pragma once

#include "AdbCommand.h"
#include "AdbResult.h"

#include <atomic>

class AdbRunner final {
public:
    // Run this blocking API on a worker thread, never on the Qt GUI thread.
    [[nodiscard]] AdbResult run(const AdbCommand &command,
                                const std::atomic_bool *cancellation = nullptr) const;
};
