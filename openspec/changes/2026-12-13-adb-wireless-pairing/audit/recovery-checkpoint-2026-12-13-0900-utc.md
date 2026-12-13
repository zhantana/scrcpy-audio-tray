# Recovery checkpoint — 2026-12-13 09:00 UTC

## Repository

- Repository: `zhantana/scrcpy-audio-tray`
- Branch: `v2-native-architecture`
- Verified HEAD: `289cf4f5cc8a9b1fcac0c099e807e5d6fea1a1ec`
- No changes to `main`, `v1-stable`, `v2-rewrite`, `legacy/**` or `src/PhoneAudioTray/**`.

## Completed in this increment

- OpenSpec proposal/design/tasks define explicit Android wireless pair then user-selected connect.
- `AdbWirelessOperationResult.h` defines typed request/result/state.
- `AdbWirelessOperationCoordinator.h/.cpp` runs pair/connect through an owned worker QThread, supports cancellation, request generation, duplicate rejection and generic redacted results.
- ADB resolution and command execution happen off the GUI thread.
- `AppController` validates the pairing endpoint and six ASCII digits, clears its local pairing-code copy, exposes operation status/cancel, and only accepts connect endpoints from the current successful mDNS snapshot with service type `_adb-tls-connect._tcp.`.
- Successful pair and connect both refresh discovery. Pair never calls connect.
- QML has a password-echo pairing code field, immediate field clear after submit, explicit Connect buttons for connect-service rows, operation state/cancel controls, and a warning that privileged local process inspection may observe the CLI pairing argument.
- Fake-ADB tests cover successful pair result redaction, cancellation, concurrent-operation rejection, invalid pairing input, current-service endpoint restriction and connect success.
- CMake includes the new coordinator/result files in both app and test targets.
- AppController retains its original QObject-parent constructor for source compatibility.

## CI evidence and current blocker

- Windows MINGW64 Release configure and build succeeded in several runs, including [49088914726](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49088914726), [49089434035](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089434035), and [49089917688](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688).
- CTest/direct QtTest currently exits 1, so the phase is **not passing** and QML smoke has not run.
- Test executable exists and its Qt6/MinGW runtime dependencies resolve.
- Custom test main confirms execution reaches `main()`, constructs `QCoreApplication`, enters `QTest::qExec`, then receives return code 1. QtTest emitted no case-level output in the previous run.
- Temporary `init()/cleanup()` markers were added to identify the last test case reached.
- Current diagnostic CI run: [49090155161](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090155161), checking out source SHA `289cf4f5cc8a9b1fcac0c099e807e5d6fea1a1ec`, currently in progress at checkpoint creation.
- Earlier artifact evidence:
  - [16665991039](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49088914726/artifacts/16665991039)
  - [16665608319](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089434035/artifacts/16665608319)
  - [16665519485](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688/artifacts/16665519485)

## Immediate next actions

1. Inspect run 49090155161; extract `[test-case] begin/end` markers from the direct Qt test output.
2. Determine whether a specific test fails, the test process output is disrupted, or the QtTest harness returns early. Fix only the demonstrated cause.
3. Once identified, remove temporary main/init/cleanup diagnostics or replace them with normal QtTest reporting.
4. Re-run Windows MINGW64 Release CI and require: build success, all CTest cases pass, QML offscreen smoke passes, artifact uploaded.
5. Update `tasks.md` with exact tested SHA and evidence.
6. Verify protected trees with GitHub compare; real phone pairing/connect remains a separate user-host acceptance gate.

## Do not claim yet

- Do not mark wireless pairing/connect implementation complete.
- Do not claim CTest or QML smoke passes.
- Do not claim real Android phone pairing, mDNS, or Wi-Fi ADB connection works.
- Do not claim secure memory erasure; pairing code is only best-effort cleared from transient QString copies and remains a process argument while adb runs.
- No auto-connect, disconnect, scrcpy session start, or audio/video forwarding has been added.
