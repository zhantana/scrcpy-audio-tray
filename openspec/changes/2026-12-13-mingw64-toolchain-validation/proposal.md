# Proposal: validate MSYS2 MINGW64 as the unified Windows toolchain

## Why

The UCRT64 experiments proved that Qt 6.12.1/Qt Quick and scrcpy v5.1 can compile, but the scrcpy executable fails to launch on the Windows runner with NTSTATUS 0xC0000139 (STATUS_ENTRYPOINT_NOT_FOUND). A trivial UCRT64 executable runs, so the unresolved entry point is in the scrcpy executable's runtime import/dependency chain.

The official scrcpy v5.1 Windows build documentation explicitly recommends the MSYS2 MINGW64 environment and mingw-w64-x86_64 packages. MINGW64 uses the MSVCRT runtime rather than UCRT and is therefore a meaningful alternative to test before selecting a production toolchain.

## Scope

- Re-run the untouched scrcpy v5.1 debug/release build and tests under MSYS2 MINGW64.
- Verify the release executable starts natively and prints its version/help.
- Build and load the same Qt Quick C++20/CMake smoke project under MINGW64.
- Capture exact compiler, Qt, CMake, Ninja, FFmpeg, SDL and libusb package versions.
- Compare MINGW64 with the already-tested UCRT64 candidate.

## Non-goals

- Do not modify scrcpy source during toolchain validation.
- Do not select MINGW64 solely because it is the upstream documented environment; require actual Windows runtime and Qt tests.
- Do not remove the UCRT64 prototype or its evidence.

## Acceptance criteria

- scrcpy v5.1 debug build and upstream tests pass under MINGW64.
- scrcpy release executable runs under native PowerShell and passes version/help checks.
- Qt Quick C++20/CMake smoke project builds and loads QML under MINGW64.
- The runtime dependency list and package versions are captured.
- Final toolchain choice is recorded in the parent native-v2 design only after both workflows pass.
