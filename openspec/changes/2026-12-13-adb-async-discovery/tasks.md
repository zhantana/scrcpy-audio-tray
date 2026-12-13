# Tasks

- [x] 1. Add OpenSpec contract for asynchronous ADB discovery, cancellation and generation handling.
- [x] 2. Extend AdbClient version/devices/mDNS calls and AdbBinaryResolver probing to accept cancellation tokens.
- [x] 3. Add immutable discovery snapshot/state types with explicit distinction between empty list and command failure.
- [x] 4. Implement worker QObject and coordinator with owned QThread, cancellation, generation IDs and deterministic shutdown.
- [x] 5. Wire AppController properties/invokable to the coordinator without running subprocess work on the GUI thread.
- [x] 6. Update QML with refresh, discovering, error, empty and device-list states; preserve truthful session status.
- [x] 7. Add fake-ADB and coordinator tests for cancellation, stale results, command failures, mDNS partial failure and shutdown (Windows CI run 49087300823 passed).
- [x] 8. Verify legacy v1 and C# v2 trees remain untouched (GitHub compare from `140318cd2cb9ecf6ebac93c80b26a17332f4ea4a` to implementation head `812fe8f49b5312d1e3ec2d84a9f3e35e7b0e5ba3` shows only this OpenSpec change and `src/native-v2/**`; no `legacy/**` or `src/PhoneAudioTray/**` paths changed).
- [x] 9. Run Windows CI; record source SHA, build, verbose CTest, QML smoke and artifact.
- [ ] 10. Add manual Windows real-platform-tools/physical-device checklist; leave it open until executed on a real host.

## Implementation checkpoint (2026-12-13)

- Added cancellation propagation from AdbBinaryResolver through AdbClient probes and commands to AdbRunner.
- Added AdbDiscoverySnapshot with explicit Ready/Error/Cancelled state, separate device-list and mDNS success flags, parsed device/service records and bounded diagnostics.
- Added a dedicated QThread worker and coordinator. Refresh requests receive monotonically increasing generations; newer requests cancel active work and replace the pending request; stale generations are suppressed.
- Wired AppController properties and refresh/cancel invokables to the coordinator. ADB process work is invoked only on the worker thread.
- Updated QML with refresh/cancel controls, status text and a discovered-device list. The session card remains explicitly inactive.
- Added initial fake-ADB tests for a successful typed snapshot and cancellation before queued work starts.
- Source implementation has been pushed to `v2-native-architecture`. The expanded race/failure tests subsequently passed Windows CI run 49087300823.
- No real Platform Tools, ADB daemon persistence, physical phone, USB driver or Wi-Fi discovery test is claimed.

## Windows CI validation (2026-12-13)

- Workflow run [49087015287](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087015287), job `150994722056`, completed successfully.
- Checkout log confirms exact source SHA `812fe8f49b5312d1e3ec2d84a9f3e35e7b0e5ba3` on `v2-native-architecture`.
- Windows Server 2025 / MINGW64 Release configure and build passed. Ninja completed all 63 build steps, including the worker/coordinator, AppController, QML resources and test executable.
- CTest passed `1/1` in 2.36 seconds; Qt offscreen QML `--smoke-test` completed successfully.
- Evidence artifact [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087015287/artifacts/16664797787), artifact ID `16664797787`.
- Earlier implementation CI runs 49086814290 and 49086911538/49086915547 also passed; run 49087015287 is the latest source including the complete-snapshot header warning correction.
- At the initial checkpoint only the successful snapshot and queued-cancellation tests existed; see the expanded regression section below for the completed follow-up coverage.
- Real Windows Platform Tools, shared ADB server persistence, USB/Wi-Fi discovery and physical-device behavior remain unverified.

### Expanded coordinator regression coverage (2026-12-13)

- Fake ADB fixtures now support marker-controlled device-list failure, mDNS failure and delayed device-list execution.
- Added tests proving mDNS failure preserves a successful device list, device-list failure is not mistaken for an empty success, a newer refresh supersedes an active generation, and coordinator destruction cancels active ADB work.
- These tests supplement the successful typed-snapshot and queued-cancellation cases. Windows CI run 49087300823 passed with the expanded test set.

## Expanded Windows CI evidence (2026-12-13)

- Workflow [49087300823](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087300823), job `150995676364`, completed successfully.
- Checkout log confirms exact source SHA `5081a53eec9226ea6507661f9a31c7d33595c720`.
- Windows Server 2025 / MINGW64 Release configure/build succeeded; CTest passed `1/1` in 4.55 seconds; Qt offscreen `--smoke-test` passed.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087300823/artifacts/16665390078), artifact ID `16665390078`.
- Task 7 is complete for the implemented fake-ADB/coordinator regression cases. Task 10 remains open because the real-host checklist has not been executed on the user's Windows PC with real Platform Tools and a physical Android device.
- The CI workflow uses the fake ADB fixture. It does not validate real ADB server lifecycle, USB drivers, Wi-Fi pairing, physical device behavior, screen capture, audio capture or end-to-end latency.
