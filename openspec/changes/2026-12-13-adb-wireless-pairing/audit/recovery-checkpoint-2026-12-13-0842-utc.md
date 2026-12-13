# Recovery checkpoint — 2026-12-13 08:42 UTC

## Repository state

- Repository: `zhantana/scrcpy-audio-tray`
- Branch: `v2-native-architecture`
- Verified remote HEAD at checkpoint: `5a2a2abda8df811552e1d11aa3ee5d4e25f99e2f`
- Protected branches remain out of scope. No changes were made to `main`, `v1-stable`, or `v2-rewrite`.
- All work in this phase is intended for `src/native-v2/**` and this OpenSpec change only.

## Previous completed milestone

The preceding mDNS visibility phase passed Windows MINGW64 Release CI:
- Workflow run: [49087898411](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087898411)
- Tested source SHA: `89c730c7714d5606602b5005393ad3c1438d69da`
- CTest: 1/1 passed.
- Qt QML offscreen smoke test passed.
- Artifact: [16664774610](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087898411/artifacts/16664774610)
- Real phone mDNS discovery remains unverified.

## Current change: explicit wireless pairing/connect

OpenSpec change: `openspec/changes/2026-12-13-adb-wireless-pairing/`
- `proposal.md`: explicit pair then user-selected connect flow; no auto-connect/session.
- `design.md`: worker-thread operation, ephemeral pairing code, output redaction and process-argument visibility limitation.
- `tasks.md`: all implementation and CI tasks remain unchecked; real phone validation is explicitly deferred.

### Source edits already pushed

1. `AdbWirelessOperationResult.h`
   - Defines operation kind/state/result and shared request structure.
2. `AdbWirelessOperationCoordinator.h/.cpp`
   - Introduces a worker-thread coordinator, cancellation token, generation and generic result messages.
   - Uses `AdbBinaryResolver` and `AdbClient::pair/connect`.
3. `AppController.h/.cpp`
   - Exposes wireless operation properties and invokable pair/connect/cancel methods.
   - Validates pairing endpoint/code before dispatch.
   - Restricts connect to an endpoint in the current mDNS snapshot with service type `_adb-tls-connect._tcp.`.
   - Successful operations currently request a discovery refresh only if the result handler is implemented; see blockers below.

### Important incomplete state / blockers — DO NOT CLAIM BUILDABLE

The source is a partial implementation and has **not** been built or tested:
- `AdbWirelessOperationCoordinator.cpp/.h` and `AdbWirelessOperationResult.h` have not yet been added to either `src/native-v2/CMakeLists.txt` or `src/native-v2/tests/CMakeLists.txt`.
- `AppController::applyWirelessOperationResult` is declared and connected but its definition has not yet been added to `AppController.cpp`.
- `AppController.cpp` uses `QVariantMap` and `AdbClient`; the current include is present for `AdbClient`, and QVariantMap is included.
- Pairing code is cleared from the controller's by-value local copy and worker request copy on common paths, but QString implicit sharing means this is best-effort lifetime reduction, not secure memory erasure. The CLI process argument remains observable to sufficiently privileged local process inspection while adb runs.
- The worker currently performs ADB binary resolution inside its operation thread, which is correct for GUI responsiveness but duplicates discovery's ADB probing.
- The worker currently uses a lambda queued via `QMetaObject::invokeMethod`; verify supported Qt 6.12 overload and moc compilation in CI.
- Destructor cancellation then `quit()/wait()` is safe only if the worker command observes cancellation and returns; test cancellation and shutdown explicitly.
- No fake-ADB tests exist yet for pairing/connect, secret redaction, cancellation, duplicate requests, stale generation or discovery refresh.
- QML pairing form and selected-service Connect buttons have not been implemented.
- There is no Windows CI run for this change.

## Immediate next steps

1. Finish the missing `applyWirelessOperationResult` implementation and ensure pair success refreshes discovery but never connects; connect success refreshes device state.
2. Add the coordinator/result source files to both application and test CMake targets.
3. Fix any API/compile issues found by checking `AdbClient::pair/connect`, resolver cancellation semantics and Qt signal/slot types.
4. Add fake-ADB tests covering input validation, exact command dispatch without logging secrets, cancellation, duplicate submit, pair/connect separation, stale generation and refresh semantics.
5. Add QML controls: pairing endpoint + password-echo code input, immediate field clearing after submit, current connect-service selection, busy/cancel/result states. Never bind/store the code in settings.
6. Run Windows MINGW64 Release CI; inspect exact checked-out SHA, CTest verbose output, QML offscreen smoke and artifact.
7. Verify protected v1/C# v2 trees are unchanged using GitHub compare.
8. Update tasks and this checkpoint with verified evidence. Do not mark real-device validation complete until the user tests with a real phone and Platform Tools on Windows.

## Security / product boundaries

- Pairing and connecting are separate explicit actions.
- Pair success may trigger discovery refresh only; never automatic connect.
- Connect only to a service endpoint in the latest successful mDNS snapshot and of the exact connect service type.
- Never persist, log or display the pairing code after submission. Do not claim secure memory zeroization.
- No automatic reconnect, no disconnect action in this increment, no scrcpy session start, no audio/video forwarding.
- No changes to legacy PowerShell v1 or C# v2.
