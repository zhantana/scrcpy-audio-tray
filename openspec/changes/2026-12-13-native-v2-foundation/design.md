# Design: native v2 foundation

## 1. Project layout

```text
src/native-v2/
  CMakeLists.txt
  app/
    main.cpp
    AppController.h
    AppController.cpp
  core/
    device/
      DeviceIdentity.h
      DeviceIdentity.cpp
    process/
      AdbCommand.h
      AdbResult.h
      AdbRunner.h
      AdbRunner.cpp
      WindowsProcessRunner.h
      WindowsProcessRunner.cpp
  qml/
    Main.qml
  tests/
    CMakeLists.txt
    AdbRunnerTest.cpp  # single Qt Test main: device identity + process runner cases
    ProcessTestHelper.cpp
```

The new tree is additive. Existing `src/PhoneAudioTray` and `legacy/v1` remain untouched.

## 2. Application shell

- Qt 6.12.1, Qt Quick and Qt Quick Controls.
- C++20 and CMake/Ninja.
- `AppController` is the narrow QObject boundary exposed to QML.
- QML starts in an honest idle state: no device connected, no active session, no latency sample.
- `--smoke-test` loads QML using the offscreen/software backend and exits without entering the UI event loop.

## 3. Device identity

A device record distinguishes physical identity from transport identity:
- Physical key prefers the ADB serial; if unavailable, use an exact mDNS service instance or endpoint identity.
- Transport key prefers the ADB transport ID, then transport kind + serial/endpoint.
- Model name is display metadata only and must never be used as a merge key.
- Same serial on USB and TCP may represent two transports for one physical device; different serials remain different even if model names are identical.

## 4. ADB process runner

- API accepts an executable path and a `QStringList` of arguments. Never invoke `cmd.exe`, PowerShell or a shell to build an ADB command.
- Use QProcess with separate stdout/stderr channels.
- Run blocking process waits only on a worker thread; callers must not block the Qt UI thread.
- Drain both output streams continuously while retaining only the configured maximum bytes. Continue draining after the cap and set `outputTruncated`.
- Use a monotonic elapsed timer for startup and total timeout.
- Cancellation is an explicit atomic token.
- Current prototype limitation: QProcess starts the child before the PID is assigned to a Job Object, leaving a descendant-creation race. `processTreeContained` only reports whether assignment succeeded; it does not prove descendants created before assignment are contained.
- Do not claim reliable Windows process-tree teardown until the suspended `CreateProcessW` launch design in `2026-12-13-windows-job-object-launch` is implemented and parent/descendant regression tests pass.
- If Job Object assignment fails in the current prototype, record the containment failure and terminate the direct child; do not claim tree cleanup succeeded.
- Return exit code, stdout, stderr, timeout/cancel flags, truncation flag and process-tree-containment status.
- Do not log PINs, command secrets or unredacted sensitive output.

## 5. Tests

- A single Qt Test executable owns exactly one `QTEST_GUILESS_MAIN` entry point; all test QObject classes or slots are registered under that runner rather than compiling multiple standalone test mains into one executable.
- Device identity: same model/different serials do not merge; same serial/different transports can group physically; distinct mDNS instances remain distinct.
- ADB runner: argument boundaries, literal metacharacters, stdout/stderr draining, output cap, timeout and cancellation.
- A helper child process is used in tests; no real Android device is required for these tests.
- CI builds and runs the tests under MINGW64 and loads the QML module offscreen.

## 6. Deferred work

- DPAPI/Credential Manager secret storage is a separate OpenSpec change.
- Device discovery and mDNS pairing are a separate service layer after the identity model.
- Session supervisor and scrcpy C ABI engine are separate changes.
- Tray lifecycle, installer and migration are deferred until the core app is functional.
