# CI validation: MSYS2 lock CRLF fix

Date: 2026-12-13

Branch: `v2-native-architecture`

## Result

The CRLF-safe package-lock parser regression suite and both real MINGW64 package-lock gates completed successfully. The dependent upstream and native-v2 validation jobs also completed successfully.

## Evidence

- **scrcpy v5.1 MINGW64 baseline**: [run 49081577646](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49081577646)
  - Checked out commit: `2550311bc564b0d8e7c2ca807dbfe0df9102840e`.
  - Regression output: `MSYS2 package lock parser tests passed (LF, CRLF, match, mismatch, missing, comments, blank lines).`
  - The real `ci/msys2/mingw64-scrcpy-packages.lock` verification command completed and the job proceeded into upstream Debug/Release builds.
  - Upstream Debug build/test and Release build completed; runtime dependency diagnosis completed.
  - Native Windows execution of the Release `scrcpy.exe --version` and `--help` checks completed; the job succeeded.
- **Qt 6 MINGW64 toolchain smoke**: [run 49081615735](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49081615735)
  - Checked out commit: `3a3632dfc99f3c6aaa5524845b4394a422a5206a`.
  - Regression output confirms LF/CRLF lock and command output, exact match, mismatch, missing package, comments and blank lines.
  - The real `ci/msys2/mingw64-qt-packages.lock` verification command completed; Qt Quick CMake build and offscreen QML smoke completed; job succeeded.
- **Native v2 MINGW64 build**: [run 49081588991](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49081588991)
  - Checked out commit: `0d5ae9827a976a68d0510e006f97fb288d82ca53`.
  - Regression output confirms LF/CRLF lock and command output, exact match, mismatch, missing package, comments and blank lines.
  - The real Qt package-lock check completed before build.
  - Native v2 configured and built; CTest reported `1/1` passed and `100% tests passed`; offscreen `--smoke-test` completed; evidence artifact uploaded.
- **Additional scrcpy baseline rerun**: [run 49081588942](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49081588942) also completed successfully, including upstream Debug/Release build and native Windows smoke checks.

## Scope and limitations

This validates the shell parser against LF/CRLF inputs and strict success/failure cases, and verifies the locked package sets in the observed MINGW64 CI environments. It also validates the listed CI build/smoke paths.

It does **not** establish Android-device connectivity, real audio capture/playback, WASAPI behavior, end-to-end acoustic latency, sustained video performance, or physical-device stability. The Native v2 CTest suite currently contains one test target; passing it is not broad functional acceptance.

## Artifacts

- [Native v2 MINGW64 evidence artifact](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49081588991/artifacts/16662258310)
