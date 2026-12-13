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

## Direct Qt test process result

- Workflow [49089434035](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089434035) successfully configured and built the test executable.
- The corrected direct invocation path `./build-native-v2/native-v2-tests.exe -v2` exists (the build linked it), but the process exited with code 1 after approximately 5.2 seconds and emitted zero bytes to stdout/stderr. CTest was not reached because the direct command failed under `pipefail`.
- Artifact: [16665608319](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089434035/artifacts/16665608319), whose `qt-test-direct.log` is empty.
- Next diagnostic must print binary existence/metadata, inspect runtime DLL resolution, and explicitly echo the direct process exit status while retaining output. Do not infer an assertion failure from this silent exit.

## Runtime dependencies and next isolation step

- Workflow [49089676059](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089676059) confirms the test executable exists and links against Qt6Core, Qt6Test, Qt6Network and MinGW runtime DLLs; `ldd` reported no unresolved dependencies.
- The executable still exits with status 1 after about five seconds and writes a zero-byte test log. Artifact: [16665104388](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089676059/artifacts/16665104388).
- Next isolate startup vs QtTest execution with an instrumented explicit test `main()` that writes flushed stderr markers before application construction, before `QTest::qExec`, and after it returns. This replaces the macro only to expose the failing boundary; it does not change production behavior.

## QtTest entry instrumentation

- Workflow [49089917688](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688) confirms the executable reaches custom `main()`, constructs `QCoreApplication`, enters `QTest::qExec`, then returns `1`.
- The explicit main markers are visible, but QtTest itself emits no case output.
- Next add per-test `init()/cleanup()` stderr markers around each Qt test function to identify whether a test begins, completes or fails silently. Keep this instrumentation temporary until the failing case is fixed and verified.
- Artifact: [16665519485](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688/artifacts/16665519485).

## Per-test boundary result

- Workflow [49090155161](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090155161) compiled successfully.
- Every existing and newly added test method emitted both `init()` begin and `cleanup()` end markers, including all wireless pairing/connect tests. No test hung and the process reached the end of the suite.
- Despite that, `QTest::qExec` returned `1` and the QtTest logger emitted no failure details.
- Artifact: [16665289204](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090155161/artifacts/16665289204).
- Next isolate each Qt test method in an individual `QTest::qExec` invocation and print its return value. This will identify the failing test even if the default QtTest logger remains silent.


## Isolated test failure identified

- Workflow [49090441690](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090441690) built the application and test executable successfully.
- The temporary per-method QtTest launcher ran every test independently. All methods returned 0 except `appControllerConnectsOnlyCurrentAdvertisedConnectService`, which returned 1. This is the first concrete failing test; it is not a general QtTest startup/runtime problem.
- The failing method checks rejection of an unadvertised endpoint, acceptance of the currently advertised `_adb-tls-connect._tcp.` endpoint, asynchronous transition to `Connected`, and the success message. The current log does not expose which assertion failed because QtTest's assertion logger remains silent in this runner configuration.
- Next step: add narrow flushed diagnostics around the two API calls and asynchronous completion, including controller state/message and operation-active state. Keep this temporary and remove it after identifying the actual cause. Do not mark pairing/connect tasks complete.
- Build evidence artifact: [16665868986](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090441690/artifacts/16665868986).


## Root cause confirmed from focused diagnostics

- Follow-up Windows CI [49091339346](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49091339346) again built successfully and isolated the same single failing test.
- Focused output:
  - An unadvertised endpoint was correctly rejected.
  - The advertised endpoint was also rejected with `Refresh discovery before connecting to a wireless service.`.
- Root cause: `AppController::applyDiscoverySnapshot()` copied the advertised services but never copied `snapshot.mdnsQuerySucceeded` into the controller's `m_mdnsQuerySucceeded` gate. The default remained false, so the valid-service connect path was permanently blocked even after a successful mDNS query.
- Corrective change: assign the query-success flag from each applied discovery snapshot before publishing the updated controller state. Add/retain a regression assertion that the advertised service is accepted after a successful snapshot.
- CI artifact: [16667060754](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49091339346/artifacts/16667060754).


## Successful Windows MINGW64 validation

- Workflow run [49091641973](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49091641973), job `151009278529`, checked out exact source SHA `366096347d7fb2112c290178ea75142496b232ed` on `v2-native-architecture`.
- Windows Server 2025 / MSYS2 MINGW64 package-lock verification and LF/CRLF parser regression tests passed.
- CMake Release configure passed; all 68 Ninja build steps completed, including `AdbWirelessOperationCoordinator.cpp`, `AppController.cpp`, and the test executable.
- Direct Qt Test executable returned exit status 0.
- CTest: `1/1` test passed; 100% pass; 5.25 seconds.
- Qt QML offscreen software-backend `--smoke-test` passed.
- Evidence artifact: [16666897150](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49091641973/artifacts/16666897150).
- This validates the automated fake-ADB and controller/coordinator test suite plus QML startup on the CI host. It does not validate a physical Android phone, real platform-tools pairing, mDNS on the user's LAN, firewall behavior, or end-to-end device acceptance.
- Root-cause fix was `m_mdnsQuerySucceeded = snapshot.mdnsQuerySucceeded;` in `AppController::applyDiscoverySnapshot()`. The standard `QTEST_GUILESS_MAIN` entry point was restored and temporary diagnostic instrumentation removed before this passing run.
- Protected-tree comparison for this interval: [612c97f...3660963](https://github.com/zhantana/scrcpy-audio-tray/compare/612c97fdd10b212589db83c25241593b767fa6ba...366096347d7fb2112c290178ea75142496b232ed). No `legacy/**` or `src/PhoneAudioTray/**` files appear in the changed-file set.
