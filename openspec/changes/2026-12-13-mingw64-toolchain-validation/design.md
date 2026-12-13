# Design: MSYS2 MINGW64 unified toolchain validation

## Rationale

The pinned scrcpy v5.1 `doc/build.md` describes MSYS2 MINGW64 as the Windows build environment and installs packages named `mingw-w64-x86_64-*`. The previous UCRT64 build compiled all 84 release steps and passed 13 upstream tests, but the resulting executable returned NTSTATUS `0xC0000139` on Windows. Its PE imports included UCRT API-set contracts, including `api-ms-win-crt-private-l1-1-0.dll`; the exact missing entry point is not yet identified.

MINGW64 is the upstream-documented alternative and uses the MSVCRT runtime. This test determines whether that runtime avoids the current loader issue while retaining Qt Quick compatibility.

## scrcpy job

- Runner: Windows x64.
- MSYS2 environment: MINGW64.
- Install official package family: `mingw-w64-x86_64-gcc`, `meson`, `ninja`, `pkg-config`, `sdl3`, `ffmpeg`.
- The current MINGW64 sync database did not resolve `mingw-w64-x86_64-libusb` even though the official package page lists it. The workflow therefore downloads the official `libusb 1.0.30-1` package archive and verifies SHA-256 `124edc26b009678a4c5e759481a364abf63ed7f2f49a53092e8bd0a47c0c0740` before `pacman -U` installation.
- Build debug and release configurations with D3D11VA enabled and the pinned prebuilt server.
- Run all upstream debug tests.
- Run `scrcpy.exe --version` and `scrcpy.exe --help` from native PowerShell with MINGW64 bin directory on PATH.

## Qt job

- Use the same isolated CMake/C++20/QML smoke project.
- Install MINGW64 Qt Base, Declarative, ShaderTools, GCC, CMake and Ninja packages.
- Build and load the QML ApplicationWindow with the offscreen/software backend.
- Record Qt package license metadata and exact package versions.

## Decision criteria

Prefer MINGW64 if both scrcpy and Qt jobs pass and runtime packaging is coherent. If scrcpy passes but Qt is unavailable or unsuitable, compare a split-toolchain C ABI approach. If both MINGW64 and UCRT64 fail, stop and isolate the missing import before further architecture work.

## Licensing

The Qt MINGW64 package has its own exact license metadata and may differ by version from the UCRT64 package. Capture the installed package versions and review the actual modules shipped; do not reuse the UCRT64 license inventory without verification.


## Critical package lock

The CI workflows now keep explicit version locks for the packages that determine the compiler/runtime, Qt, FFmpeg, SDL, libusb, Meson and Ninja toolchains:
- `ci/msys2/mingw64-scrcpy-packages.lock`
- `ci/msys2/mingw64-qt-packages.lock`

`tools/ci/verify_msys2_lock.sh` compares installed package versions from `pacman -Q` with these lock files and fails the job on drift. The full `pacman -Q` inventory is still uploaded as an artifact for each run; the lock files intentionally focus on critical direct toolchain/runtime packages rather than freezing every transitive MSYS2 base utility.
