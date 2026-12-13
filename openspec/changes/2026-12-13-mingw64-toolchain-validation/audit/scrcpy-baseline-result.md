# scrcpy v5.1 MINGW64 Windows baseline CI result

Date: 2026-12-13  
Workflow run: 49079551636  
Conclusion: success.

## Source and server identity

- Repository submodule: Genymobile/scrcpy v5.1.
- Pinned source commit: `3d624f8bab1295f3e8afc104296024128f62189a`.
- Official Android server SHA-256: `7adb82c9634e015df3b34d7eef44a2a0fde4cd2a5d302a886e438e47f15c1739`.
- Pinned libusb MINGW64 package: `mingw-w64-x86_64-libusb 1.0.30-1`, verified SHA-256 `124edc26b009678a4c5e759481a364abf63ed7f2f49a53092e8bd0a47c0c0740`.

## Toolchain and dependencies

- Environment: MSYS2 MINGW64.
- GCC: 16.2.0-7.
- GNU binutils: 2.47-5.
- Meson: 1.12.1-3.
- Ninja: 1.13.2-1.
- pkgconf: 1~3.0.11-2.
- FFmpeg: 9.1-2 (libavcodec 63.24.100, libavformat 63.16.100, libavutil 61.19.100, libswresample 7.6.100).
- SDL: 3.4.22-1.
- dav1d: 1.5.5-1.
- libusb: 1.0.30-1.
- Runtime uses the MINGW64/MSVCRT toolchain and DLLs under /mingw64/bin.

## Build and test evidence

- Debug Meson configuration succeeded with `d3d11va=true`, `portable=true`, and the pinned prebuilt Android server.
- Debug build succeeded.
- Upstream test suite: **13 passed, 0 failed**.
- Release Meson configuration succeeded.
- Release build succeeded; all 84 Ninja build steps completed.
- D3D11VA interop source compiled.
- Native PowerShell executed the MINGW64 hello-world runtime check successfully.
- Native PowerShell executed `scrcpy.exe --version` successfully and reported scrcpy 5.1.
- Native PowerShell executed `scrcpy.exe --help` successfully.
- `ldd` resolved the scrcpy runtime dependencies from Windows system DLLs and /mingw64/bin; no unresolved DLL was reported.
- Release executable SHA-256: `F45E1C96975C8FD2B28F01AD248F2D983C45F67F29C07D8EF7C10373BC6FCE3B`.

## Toolchain decision

MINGW64 is validated as the unified Windows build candidate:
- the Qt 6.12.1 / C++20 / CMake / Ninja smoke test passed under MINGW64 (CI run 49078975723);
- the pinned scrcpy v5.1 host debug/release build, 13 tests, and native Windows runtime smoke all passed under MINGW64 (this run);
- this matches the upstream scrcpy v5.1 Windows build documentation.

UCRT64 remains rejected for the scrcpy host at this stage: its build and 13 tests passed, but the release executable failed native Windows loading with NTSTATUS 0xC0000139. No production source changes were made during either baseline test.

## Remaining gates

- Lock/check the exact MSYS2 package versions used by production CI.
- Complete the third-party license/notice and LGPL packaging review.
- Build the in-process scrcpy session API and Qt frame/audio sinks.
- Run physical Android-device and audio-latency measurements; no hardware performance claim is made by this CI run.
