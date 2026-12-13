# CI attempt log — 2026-12-13

## First integrated build

- Workflow: [49088914726](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49088914726)
- Checked-out source SHA: `612c97fdd10b212589db83c25241593b767fa6ba`
- Windows Server 2025 / MINGW64 toolchain setup and lock verification passed.
- CMake configure passed.
- Native application and test executable both compiled and linked successfully, including `AdbWirelessOperationCoordinator.cpp`.
- CTest failed: `native-v2-tests` returned failure after 5.14 seconds.
- The captured CTest log contains no Qt Test case output or failure details, so the failing case is not yet identified. The uploaded evidence artifact is [16665991039](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49088914726/artifacts/16665991039).
- This is not a passing validation. QML smoke was skipped because CTest failed.

## Diagnostic action

The next CI revision must run the test executable directly with Qt Test verbose output before/alongside CTest, preserving its exit code and output in the artifact. This distinguishes an early process crash/abort from an individual test assertion or test timeout.

## Source-level status at first integrated build

- CMake now includes the wireless coordinator and result header in both application and test targets.
- AppController implements result handling and refreshes discovery after successful pair/connect; pair does not auto-connect.
- QML includes explicit pairing input, password echo, immediate clear after submit, explicit Connect buttons only for current connect-service rows, cancellation/status display, and a process-argument visibility warning.
- Tests cover successful pair result redaction, cancellation, duplicate operation rejection, AppController pairing validation, current advertised endpoint restriction, and connect success.
- Build success confirms compile/link only. Tests and QML smoke remain unverified.

## Verbose test launcher correction

- Workflow run [49089241624](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089241624) compiled and linked successfully.
- The direct verbose test command initially used the wrong executable path (`build-native-v2/tests/native-v2-tests.exe`). CTest's own verbose output identifies the actual target path as `build-native-v2/native-v2-tests.exe`.
- This diagnostic run therefore failed before launching the test process; it provides no evidence about the underlying test failure.
- Correct the direct command path and rerun before interpreting test results.
