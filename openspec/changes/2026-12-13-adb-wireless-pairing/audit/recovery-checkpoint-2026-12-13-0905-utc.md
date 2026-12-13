# Recovery checkpoint — 2026-12-13 09:05 UTC

## Repository state

- Repository: `zhantana/scrcpy-audio-tray`
- Branch: `v2-native-architecture`
- Verified implementation HEAD before this checkpoint: `2580950469b70078cab5bd6460fcbcc6898989a0`
- Protected branches remain untouched; all source edits are confined to `src/native-v2/**`.
- Latest CI run: [49090441690](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090441690), testing source SHA `2580950469b70078cab5bd6460fcbcc6898989a0`; it was in progress at checkpoint creation.

## Feature work already pushed

- Explicit asynchronous Android wireless pairing and connect design is in `proposal.md` and `design.md`.
- Typed request/result/state and worker-thread coordinator implemented.
- ADB binary resolution, pair/connect commands, cancellation and duplicate-request rejection run off the GUI thread.
- AppController validates endpoint and six ASCII digits, exposes state/cancel, rejects connect requests unless endpoint belongs to current successful mDNS snapshot and service type is `_adb-tls-connect._tcp.`.
- Pair success refreshes discovery only; it never auto-connects. Explicit connect success also refreshes discovery.
- QML contains pairing endpoint/code fields, password echo, immediate clear, explicit Connect buttons, operation status/cancel, and security note about process-argument visibility.
- Fake-ADB tests added for pair result redaction, cancellation, duplicate operation rejection, pairing validation, current mDNS endpoint restriction and connect success.
- CMake includes coordinator/result sources in app and test targets.
- AppController retains the QObject-parent constructor overload.

## CI history / diagnostics

- Windows MINGW64 Release configure/build succeeds, including the new coordinator and test binary.
- CTest has not passed yet. QML smoke is skipped when the test step fails.
- [49088914726](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49088914726): build passed; CTest failed with no QtTest output.
- [49089434035](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089434035): build passed; corrected direct invocation still returned 1 with empty output.
- [49089676059](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089676059): executable exists; ldd resolves Qt6/MinGW runtime dependencies; process returned 1.
- [49089917688](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688): instrumented main reached QCoreApplication and QTest::qExec; qExec returned 1.
- [49090155161](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090155161): all test functions emitted init/cleanup markers, but qExec still returned 1. This confirms the test suite ran through; no test hung.
- Latest [49090441690](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090441690) changes the temporary test main to invoke each Qt test method separately and print its individual return value. Await result.
- Previous diagnostic artifacts: [16665104388](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089676059/artifacts/16665104388), [16665519485](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49089917688/artifacts/16665519485), [16665289204](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49090155161/artifacts/16665289204).

## Immediate next steps

1. Inspect run 49090441690 logs/artifact for `[test-isolated]` return codes.
2. Fix only the failing test or the behavior it exposes; preserve the product semantics and security boundaries.
3. Restore the normal QtTest entry point after diagnosis, retain ordinary useful test reporting, and rerun Windows MINGW64 Release CI.
4. Require build, CTest and QML offscreen smoke to pass before marking implementation tasks complete.
5. Verify the protected-tree compare and update tasks/checkpoint with exact source SHA and evidence.
6. Real Android phone pairing/connect remains a separate manual acceptance gate.

## Explicit non-claims

- No passing CTest or QML smoke claim yet.
- No real phone pairing, mDNS or Wi-Fi ADB acceptance claim.
- No secure-memory-erasure claim; pairing code is best-effort cleared from transient QString copies and is observable as a CLI process argument while adb runs.
- No auto-connect, disconnect, scrcpy session start, or audio/video forwarding.
