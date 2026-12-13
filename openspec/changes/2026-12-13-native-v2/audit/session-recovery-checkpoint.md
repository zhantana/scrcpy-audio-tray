# Session recovery checkpoint

Date: 2026-12-13

## Purpose

Record a durable recovery point after a conversation interruption. This file is a status snapshot only; it does not approve a new architecture or source patch.

## Repository state verified

- Repository: `zhantana/scrcpy-audio-tray`
- Working branch: `v2-native-architecture`
- Protected branches remain out of scope: `main`, `v1-stable`, and `v2-rewrite`.
- A GitHub compare against the previously recorded checkpoint commit `ca9ea4915eda9b85e86ebc13872303677cb26b6f` reports `v2-native-architecture` as 128 commits ahead and 0 behind.
- The compare reports additional committed work beyond that earlier checkpoint, including native-v2 scaffolding, Qt smoke workflows, pinned scrcpy source integration, audio-latency tooling, CI workflows, and several OpenSpec changes.
- This API comparison did not expose the current branch-head SHA in its compact result. Do not infer or fabricate it; retrieve it explicitly before any operation requiring an expected-head lease.

## Existing durable artifacts verified on the branch

### Native v2 and architecture

- `openspec/changes/2026-12-13-native-v2/proposal.md`
- `openspec/changes/2026-12-13-native-v2/design.md`
- `openspec/changes/2026-12-13-native-v2/tasks.md`
- `openspec/changes/2026-12-13-native-v2/audit/phase-0-initial-audit.md`
- `openspec/changes/2026-12-13-native-v2/audit/phase-0-follow-up-audit.md`
- `openspec/changes/2026-12-13-native-v2/audit/parity-matrix.md`

### Controlled scrcpy source integration

- `openspec/changes/2026-12-13-controlled-scrcpy-fork/proposal.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/design.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/tasks.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-audio-pipeline.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-qt-rendering-interop.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/third-party-license-inventory.md`

### Toolchain and upstream baseline

- `openspec/changes/2026-12-13-mingw64-toolchain-validation/`
- `openspec/changes/2026-12-13-mingw64-toolchain-validation/audit/scrcpy-baseline-result.md`
- `openspec/changes/2026-12-13-qt6-ucrt64-toolchain-prototype/`
- `openspec/changes/2026-12-13-scrcpy-windows-baseline-ci/`
- `openspec/changes/2026-12-13-audio-latency-benchmark/`

### Committed implementation/tooling reported by compare

- `src/native-v2/` contains a CMake/Qt Quick application skeleton, AppController, initial QML shell, device identity code and a test target.
- `third_party/scrcpy` is recorded as a pinned submodule; `third_party/patches/scrcpy/` contains the patch-series policy/manifest.
- `tools/audio_latency/` contains probe generation, recording analysis, aggregation and tests.
- GitHub Actions workflows exist for scrcpy Windows/MINGW64 baselines and Qt smoke builds.

These are repository-presence findings, not a claim that the native application is feature-complete or that physical-device acceptance has passed.

## Corrected audit document location

The baseline result referenced by `2026-12-13-controlled-scrcpy-fork/tasks.md` is stored under:

`openspec/changes/2026-12-13-mingw64-toolchain-validation/audit/scrcpy-baseline-result.md`

It is not under the controlled-fork change's own `audit/` directory. Future references must use the actual path.

## Current evidence boundaries

- The scrcpy v5.1 source audit is static source inspection.
- The repository contains CI workflow definitions and an audit document reporting a MINGW64 baseline build and 13/13 tests. Before relying on those results for release decisions, inspect the referenced workflow run and artifacts directly.
- A Qt smoke workflow/prototype is not equivalent to a complete native-v2 build, runtime validation, or device test.
- No claim is made here that the native engine, WASAPI output, Android device matrix, audio latency targets, installer, or full feature parity have passed.
- No new scrcpy source patch is introduced by this checkpoint.

## Recovery procedure

1. Read this checkpoint and the linked OpenSpec task files before continuing.
2. Confirm the latest branch head and current CI evidence from GitHub.
3. Resume with the next unchecked task in the relevant OpenSpec change.
4. For each independently completed step, update the relevant `tasks.md` and evidence/audit file, push it to `v2-native-architecture`, report the commit and links, then pause at that checkpoint.
5. Never modify protected branches without explicit user approval.

## Recovery update: typed ADB discovery and binary resolver (2026-12-13 08:12 UTC)

The following work was added after the earlier checkpoint:

### ADB discovery/client layer

- `src/native-v2/core/device/AdbBinaryInfo.h`, `AdbClient.h/.cpp`, `AdbDeviceRecord.h`, and `AdbDeviceParser.h/.cpp` now provide version probing, typed ADB commands, strict endpoint/pairing/serial validation, `devices -l` parsing, and mDNS service parsing.
- Same-model devices remain distinct by serial/transport identity; model is display metadata only.
- Operational ADB commands use the explicit persistent-child policy only after the candidate executable passes the ADB path/version probe. The initial probe itself uses tree termination.
- Fixture-based tests cover command argument boundaries, parser behavior, identity, endpoint validation and fake ADB invocation.
- Successful Windows CI: [run 49085365909](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085365909), source `dccc8922245434590ec574aac9fd0d2f9dee0b4c`, CTest 1/1 and QML offscreen smoke passed. Follow-up verbose test run [49085456629](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085456629), source `edc840073f88b53260b6303634a0a4d18d0175bb`, also succeeded.
- Real Platform Tools/ADB daemon integration remains open; the CI fixture is not a real ADB server.

### ADB binary resolver

- Added `AdbBinaryResolver.h/.cpp`, wired into both app and test CMake targets.
- Resolution order: configured path, ANDROID_SDK_ROOT, ANDROID_HOME, Windows LOCALAPPDATA Android SDK path, then PATH.
- Candidate normalization/deduplication, source attribution, validation fall-through and candidate diagnostics are implemented.
- Qt tests cover order, Windows case-insensitive deduplication, configured path precedence, rejected-candidate fallback and all-invalid behavior.
- OpenSpec: `openspec/changes/2026-12-13-adb-binary-resolution/`; tasks 1–7 checked, task 8 awaits CI.
- Source commit: `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21`.
- CI run [49085763829](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829) has since completed successfully; exact evidence is recorded below.

### Current branch and boundaries

- Repository: `zhantana/scrcpy-audio-tray`
- Only working branch: `v2-native-architecture`
- Last known source head before this checkpoint: `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21`; the OpenSpec checkpoint commit follows it.
- Protected branches `main`, `v1-stable`, and `v2-rewrite` remain untouched.
- At the time this original checkpoint was written, resolver CI was pending. The later successful run is recorded in the recovery update below. Do not claim physical-device, real ADB server, WASAPI, end-to-end audio, performance, or full parity validation.


## Recovery update: ADB binary resolver CI completed (2026-12-13 08:17 UTC)

- Workflow run [49085763829](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829), job `150990712298` (`native-v2`), completed with conclusion `success`.
- Checkout log confirms source SHA `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21` on branch `v2-native-architecture`.
- Windows Server 2025 / MINGW64 Release configuration and build passed; Ninja completed all 60 steps, including the ADB resolver/client and tests.
- Verbose CTest: `native-v2-tests` passed, 100% tests passed (1/1), 2.34 seconds. QML offscreen `--smoke-test` passed.
- Artifact `16664460800`: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829/artifacts/16664460800). Contains CTest log, package lock/inventory and toolchain/Qt version evidence.
- OpenSpec task 8 is now checked in `openspec/changes/2026-12-13-adb-binary-resolution/tasks.md`.
- CI success does not establish real SDK/ADB integration, ADB daemon persistence, physical Android discovery, or UI integration.

## Current verified checkpoint after CI documentation

- Branch: `v2-native-architecture`
- Latest documentation commit before this follow-up correction: `e82f1438013a5777e9e7d9a1decedcda7597618a`.
- Resolver source commit validated by CI: `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21`.
- Protected branches `main`, `v1-stable`, and `v2-rewrite` remain out of scope.

- The OpenSpec checkpoint documents have been fetched again from the remote branch after each write; this verifies their committed contents, not local working-tree state.

## Recovery update: asynchronous ADB discovery coordinator (2026-12-13 08:28 UTC)

### OpenSpec and implementation

- New OpenSpec change: `openspec/changes/2026-12-13-adb-async-discovery/` (proposal, design, tasks and manual Windows integration checklist).
- Cancellation now propagates through `AdbBinaryResolver`, `AdbClient::probe` and ADB commands into the existing `AdbRunner` cancellation token.
- Added `AdbDiscoverySnapshot` with explicit Ready/Error/Cancelled states, separate device-list and mDNS success flags, typed device/service records and diagnostics.
- Added a dedicated QThread worker and coordinator. Refresh generations are monotonic; a newer refresh cancels the active request and replaces any pending request; stale results are suppressed.
- AppController now exposes discovery state, status, discovered devices, and refresh/cancel invokables. QML has refresh/cancel controls and a real ADB device list. Session status remains explicitly inactive.
- Initial fake-ADB tests cover successful discovery snapshot publication and cancellation before queued work starts. More complete in-flight supersession, shutdown-race, device-list failure and mDNS partial-failure fixtures remain open.
- Manual physical-host checklist is at `openspec/changes/2026-12-13-adb-async-discovery/audit/manual-windows-integration.md`.

### CI evidence

- Latest Windows CI run [49087015287](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087015287), job `150994722056`, passed.
- Exact checked-out source SHA: `812fe8f49b5312d1e3ec2d84a9f3e35e7b0e5ba3`.
- Windows Server 2025 / MINGW64 Release build completed all 63 Ninja steps; CTest passed `1/1` in 2.36 seconds; QML offscreen `--smoke-test` passed.
- Artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087015287/artifacts/16664797787), ID `16664797787`.
- OpenSpec tasks 1–6, 8 and 9 are checked. Task 7 (expanded regression coverage) and task 10 (real Windows/phone integration) remain open.

### Scope and boundaries

- Compare from the branch head at the beginning of this work interval, `140318cd2cb9ecf6ebac93c80b26a17332f4ea4a`, to implementation source `812fe8f49b5312d1e3ec2d84a9f3e35e7b0e5ba3` shows only the new OpenSpec change and `src/native-v2/**`; no `legacy/**` or `src/PhoneAudioTray/**` paths changed.
- Protected branches `main`, `v1-stable` and `v2-rewrite` were not modified.
- CI uses a fake `adb.exe`; no real Platform Tools installation, ADB daemon persistence, USB driver, Wi-Fi pairing, physical Android device, WASAPI, media session or latency acceptance is claimed.
- The coordinator does not automatically pair/connect devices and does not start a forwarding session.

## Recovery update: expanded async discovery regression tests passed (2026-12-13 08:32 UTC)

- Expanded fake-ADB/coordinator tests cover: successful typed snapshot; cancellation before queued work starts; mDNS failure preserving successful device results; device-list command failure distinguished from empty success; active-generation supersession; coordinator destruction during active ADB work.
- Windows CI [run 49087300823](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087300823), job `150995676364`, completed successfully.
- Exact tested source SHA: `5081a53eec9226ea6507661f9a31c7d33595c720`.
- Windows Server 2025 / MINGW64 Release build succeeded; CTest `1/1` passed in 4.55 seconds; Qt offscreen QML `--smoke-test` passed.
- Artifact [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087300823/artifacts/16665390078), ID `16665390078`.
- OpenSpec change `2026-12-13-adb-async-discovery`: tasks 1–9 complete; task 10 remains open until manual execution on a real Windows host with real Platform Tools and an Android device.
- The latest branch contains subsequent documentation-only checkpoint commits after the tested source SHA. The test evidence must be attributed to `5081a53e...`, not automatically to later branch HEAD.
- No claim of real ADB server persistence, USB/Wi-Fi physical-device discovery, screen/audio capture, WASAPI, or end-to-end latency acceptance.

## Recovery update: ADB mDNS service visibility (2026-12-13 08:38 UTC)

- New OpenSpec change: `openspec/changes/2026-12-13-mdns-service-visibility/` (proposal, design, tasks).
- AppController now exposes `discoveredServices` and `mdnsStatus`; parsed mDNS service instance/type/endpoint records are mapped to read-only QVariant models.
- QML displays advertised wireless debugging services separately from the records returned by `adb devices -l`; it displays service instance + service type and endpoint.
- Successful empty mDNS results and mDNS query failures have different UI status text. No pair/connect/disconnect or forwarding/session action was added.
- AppController tests verify service field mapping, advertised-service count, successful empty result and query-failure status.
- Windows CI [run 49087898411](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087898411), job `150997543361`, passed on exact source SHA `89c730c7714d5606602b5005393ad3c1438d69da`.
- Windows Server 2025 / MINGW64 Release configure/build passed; CTest `1/1` passed in 4.68 seconds; QML offscreen `--smoke-test` passed.
- Artifact [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49087898411/artifacts/16664774610), ID `16664774610`.
- GitHub compare from pre-change checkpoint `d5704b7246c810e6add8711d0fd9c23d0b145a14` to source `89c730c7714d5606602b5005393ad3c1438d69da` shows only the new OpenSpec change and `src/native-v2/**`; no `legacy/**` or `src/PhoneAudioTray/**` changes.
- Real Android wireless debugging discovery is not validated. Task 8 remains open until tested with real Platform Tools and a physical device on the user's Windows PC.
