# Tasks

- [x] 1. Define AdbBinaryInfo and trusted ADB executable validation/version parsing.
- [x] 2. Implement AdbClient command construction using structured QStringList arguments.
- [x] 3. Ensure the trusted adb.exe adapter selects PreservePersistentChildren and generic commands retain TerminateTree.
- [x] 4. Implement pure parser for adb devices -l records and diagnostics.
- [x] 5. Implement pure parser for adb mdns services preserving service instance and endpoint.
- [x] 6. Implement strict host:port, pairing-code and serial validators.
- [x] 7. Add fixture-based tests for parser, validators and command argument boundaries.
- [x] 8. Integrate device discovery snapshot with DeviceIdentity without model-name merging.
- [x] 9. Run Windows CI and record exact source SHA, job logs, CTest output and artifact.
- [ ] 10. Add manual real-platform-tools integration checklist for ADB server persistence and pipe EOF; do not mark complete until run on Windows.
- [x] 11. Keep UI disconnected state truthful until the asynchronous coordinator is implemented and verified.

## Implementation checkpoint (2026-12-13)

- Added AdbBinaryInfo and a probe that requires an absolute existing executable, runs --version through the structured runner, and parses both the ADB protocol version and platform-tools version.
- Added AdbClient wrappers for --version, devices -l, mdns services, start-server, connect, pair, disconnect and explicit-serial get-state. All trusted ADB invocations select PreservePersistentChildren; generic AdbCommand defaults remain TerminateTree.
- Added pure devices -l and mDNS parsers. Records retain exact serial/service identity, transport ID, endpoint, state, metadata and source. Model remains display metadata only.
- Added endpoint validation for IPv4, DNS hostnames and bracketed IPv6, port range 1–65535, exact six-digit ASCII pairing codes, and bounded serial validation.
- Added fake ADB helper fixtures and Qt tests for binary version probing, same-model distinct devices, mDNS identity, structured arguments and invalid input rejection.
- New code is pushed through commit `a04cbab3e07af46642daf28ebab6ee13b719e460`. Windows CI is pending; task 9 remains open until the current source commit builds and all tests pass.
- The AppController and QML still report no device connected; discovery is not yet asynchronous or wired into the UI. This is intentional until the coordinator/lifecycle boundary is implemented.
- Task 10 remains open for a manual integration test against the exact pinned Windows platform-tools binary, including ADB server persistence and output-pipe EOF.

## First Windows CI build failure and correction (2026-12-13)

- CI run [49084801112](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084801112) configured successfully but failed compiling the application target: AdbClient.h includes AdbRunner.h from the sibling core/process directory, which was not on the app target's include path.
- Added core/device and core/process to the native application target's private include directories (commit `4c2af9ee837943145099cfbe881af8bbe499b85c`). The parser/client test target already had these include directories.
- The corrected source is awaiting the next Windows CI run; no test-pass claim is made from the failed run.
- Restricted PreservePersistentChildren to AdbClient instances created from an absolute existing adb executable path. The initial --version probe uses TerminateTree, so an unvalidated candidate cannot leave persistent descendants. Tests stage the helper under the adb.exe basename and verify a non-ADB helper path is rejected.

## First parser/client CI failure and diagnostic improvement (2026-12-13)

- Run [49084969434](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084969434) compiled the new ADB client/parser application target but CTest failed in 2.13 seconds. The default CTest output did not expose the failing Qt test function.
- Updated the Native v2 workflow to run CTest in verbose mode and retain the complete output in ci-evidence-native-v2/ctest.log (commit `10de9c6de34b3ac3dae50cbefccf0e366e093c27`).
- Added the app target's missing core/device and core/process include directories in commit `4c2af9ee837943145099cfbe881af8bbe499b85c`; the later fake-adb staging and trusted-basename changes are included in the newer CI run.
- The latest CI run for the corrected source is pending; no parser/client test-pass claim is made yet.
- The verbose CTest workflow run [49085210810](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085210810) confirmed the test executable returned failure, but Qt Test emitted no per-case diagnostics. Updated the CTest command to pass Qt Test's -v1 switch so the next run identifies the exact failing slot (commit `edc840073f88b53260b6303634a0a4d18d0175bb`).

## Successful ADB client/parser Windows CI checkpoint (2026-12-13)

- Workflow run [49085365909](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085365909) checked out source commit `dccc8922245434590ec574aac9fd0d2f9dee0b4c` and completed successfully.
- Job: `150989452253`. The native application and tests compiled; CTest passed `1/1` in 2.19 seconds; QML offscreen smoke passed; evidence artifact uploaded.
- The successful run covers the staged adb.exe fixture, binary version probe, process policy metadata, devices -l parsing, distinct same-model identities, mDNS identity, connect/pair/get-state argument construction and input validation.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085365909/artifacts/16664071457).
- The follow-up CTest -v1 diagnostic option is being validated in run 49085456629; it changes test reporting only.
- Task 10 remains open for real platform-tools integration on a Windows host. CI uses a fake adb.exe fixture, not the actual ADB daemon.

## Test-fixture corrections before successful run

- The earlier CTest failures were in the new ADB client assertions, not the application build. The test fixture needed to be staged as adb.exe because AdbClient intentionally rejects arbitrary executable names; several tests still referenced the generic helper path. The Windows QTextStream fixture also emits CRLF, while assertions expected LF.
- Corrected all ADB client tests to use the staged adb.exe fixture, retained one explicit negative test for the generic helper path, and normalized CRLF before comparing command output (commit `dccc8922245434590ec574aac9fd0d2f9dee0b4c`).
- Run 49085365909 then passed the full test executable.

## Verbose-test CI confirmation (2026-12-13)

- Workflow run [49085456629](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085456629) checked out commit `edc840073f88b53260b6303634a0a4d18d0175bb` and succeeded.
- CTest invoked native-v2-tests.exe with Qt Test `-v1`, passed `1/1` in 2.16 seconds; the QML offscreen smoke also passed.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085456629/artifacts/16664046866).
- The executable is validated only through the fake adb.exe fixture in CI. The exact real platform-tools ADB server startup, persistence and pipe EOF remain untested and are intentionally left as task 10.
