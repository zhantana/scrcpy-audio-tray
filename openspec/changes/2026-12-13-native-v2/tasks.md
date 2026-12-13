# Tasks: Native C++ v2

## Phase 0 — Audit and baseline
- [ ] 0.1 Inventory all v1 and current C# v2 capabilities; map each to an OpenSpec requirement and parity status.
- [ ] 0.2 Review all existing OpenSpec specs and archived changes; resolve contradictions and obsolete behavior.
- [ ] 0.3 Build and run current v2 on Windows; record compiler output, self-test output and known defects.
- [ ] 0.4 Establish repeatable audio/video latency, jitter, FPS, dropped-frame, CPU/GPU, memory and reconnect baselines.
- [ ] 0.5 Create a physical-device test matrix: Android versions, chipsets, USB transports, Wi-Fi, screen resolutions and audio outputs.
- [ ] 0.6 Verify scrcpy source/server version, licensing, build dependencies and protocol behavior.
- [x] 0.7 Resolve the project-rule conflict: user authorized scrcpy source modification; project rules now permit a controlled, pinned, licensed and testable fork. Implementation gates remain in `2026-12-13-controlled-scrcpy-fork/tasks.md`.
- [ ] 0.8 Map every authoritative and archived OpenSpec scenario to a concrete automated/manual acceptance test, including evidence owner and environment.
- [ ] 0.9 Resolve initial session concurrency, audio routing, startup behavior, PIN migration consent, embedding policy and Windows target matrix.
- [ ] 0.10 Validate device identity, ADB process safety, secret storage, keep-awake restoration and owned-process lifecycle against the follow-up audit.

## Phase 1 — OpenSpec and engineering foundation
- [ ] 1.1 Approve the native C++/Qt architecture and freeze the v1 compatibility contract.
- [ ] 1.2 Define capability specs: device identity/discovery, safe ADB process execution, session lifecycle, audio, video, controls, hotkeys, tray, unlock/secret storage, configuration, diagnostics and packaging.
- [ ] 1.3 Add CMake/Ninja/MSVC project skeleton and pinned dependency manifest.
- [ ] 1.4 Add unit/integration test projects and Windows CI build.
- [ ] 1.5 Add structured logging, crash handling, redaction and support bundle.
- [ ] 1.6 Add versioned configuration store, atomic writes and migration tests.

## Phase 2 — Device and session core
- [x] 2.1 Implement asynchronous ADB execution orchestration with cancellation, timeout and explicit serial targeting (AdbRunner runs on the owned discovery worker thread; cancellation propagates through resolver/client; Windows CI run 49087015287 passed).
- [ ] 2.2 Implement USB/Wi-Fi/mDNS discovery, pairing, aliases and deduplication.
- [ ] 2.3 Implement per-device session state machine and deterministic teardown.
- [ ] 2.4 Implement reconnect, transport preference and manual-selection precedence.
- [ ] 2.5 Implement single-instance guard and process supervision.

## Phase 3 — Native media engine
- [ ] 3.1 Add pinned scrcpy server/client protocol fixtures and compatibility tests.
- [ ] 3.2 Implement ADB tunnel setup, socket lifecycle and protocol negotiation.
- [ ] 3.3 Integrate/refactor demux and decode components; preserve upstream notices and licenses.
- [ ] 3.4 Implement audio decode, bounded jitter buffering, resampling and WASAPI output.
- [ ] 3.5 Implement video decode, frame queue, renderer, orientation and frame pacing.
- [ ] 3.6 Implement device control/input messages and clipboard behavior where required.
- [ ] 3.7 Add codec capability probing and safe fallback.
- [ ] 3.8 Compare native engine against official scrcpy backend and publish benchmark results.

## Phase 4 — Modern desktop experience
- [ ] 4.1 Implement Qt Quick shell, navigation, theme and responsive layout.
- [ ] 4.2 Implement device dashboard and device details.
- [ ] 4.3 Implement Studio preview, fullscreen and native window mode.
- [ ] 4.4 Implement audio/video quality presets and advanced settings.
- [ ] 4.5 Implement tray icon, global hotkeys and startup behavior.
- [ ] 4.6 Implement unlock workflow without storing plaintext secrets by default.
- [ ] 4.7 Implement diagnostics dashboard and exportable support bundle.

## Phase 5 — Compatibility, installer and hardening
- [ ] 5.1 Implement v1 settings import with backup and explicit secret migration policy.
- [ ] 5.2 Verify v1 and v2 coexistence, independent upgrade and independent uninstall.
- [ ] 5.3 Add installer signing/hash manifest and dependency provenance.
- [ ] 5.4 Add soak tests, rapid start/stop, device hotplug, network loss and multi-device tests.
- [ ] 5.5 Add crash recovery, corrupted config recovery and orphan-process tests.
- [ ] 5.6 Produce release candidate and rollback instructions.

## Phase 6 — Acceptance and promotion
- [ ] 6.1 Complete v1 feature parity checklist.
- [ ] 6.2 Complete physical-device test matrix.
- [ ] 6.3 Publish baseline-vs-native benchmark report with raw data.
- [ ] 6.4 Confirm no unresolved critical/high severity defects.
- [ ] 6.5 Release native v2 as opt-in preview.
- [ ] 6.6 Promote native backend only after acceptance; retain external scrcpy fallback for one stable release.
- [ ] 6.7 Archive this change and merge accepted capability specs into `openspec/specs/`.

### Phase 2.1 completion evidence (2026-12-13)

- The low-level AdbRunner remains a blocking, cancellable process primitive; the application-facing asynchronous boundary is the dedicated QThread-based AdbDiscoveryCoordinator. No subprocess work is performed on the GUI thread.
- AdbClient supports cancellation on probes and commands, including explicit-serial `getState`.
- Generation IDs suppress stale discovery results; refresh supersedes active work and coalesces pending work; shutdown cancels and joins the owned worker thread.
- Windows CI: [run 49087015287](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087015287), source `812fe8f49b5312d1e3ec2d84a9f3e35e7b0e5ba3`, CTest 1/1 passed, QML offscreen smoke passed.
- This does not complete Phase 2.2: pairing workflows, aliases and manual transport preference are not implemented.
