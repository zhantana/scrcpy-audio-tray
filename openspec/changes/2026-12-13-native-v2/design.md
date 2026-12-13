# Design: Native C++ v2 architecture

## 1. Architecture overview

```text
Qt Quick / QML UI
      |
C++ Presentation + Application Services
      |
Session Orchestrator ---- Device Registry ---- Config / Profile Store
      |
Media Session API
      |
+-------------------------------+
| Native scrcpy-compatible host |
| ADB tunnel / protocol         |
| Demux / decode / render       |
| Audio decode / WASAPI output  |
| Input / control messages      |
+-------------------------------+
      | ADB reverse/forward
Android scrcpy-compatible server (Java, pinned version)
      |
Android MediaCodec / Audio APIs / input injection
```

The UI must never own ADB processes, sockets, codec objects, or session state. The application layer coordinates commands and consumes typed events. Media sessions are isolated per device and have explicit start/stop/recovery state machines.

## 2. Technology decisions

- Language: C++20 baseline; enable C++23 selectively after compiler/Qt compatibility checks.
- UI: Qt 6. Qt Quick/QML is preferred for a polished modern interface; C++ owns view models and services. Avoid embedding business logic in QML.
- Build: CMake + Ninja for the application, Meson for the pinned upstream scrcpy host. Selected Windows toolchain: MSYS2 MINGW64, GCC 16.2.0, Qt 6.12.1, CMake 4.5.1, Ninja 1.13.2, Meson 1.12.1. The pinned scrcpy v5.1 host build, 13 upstream tests, and native Windows version/help smoke all pass under MINGW64. UCRT64 is not selected because its scrcpy release executable failed native Windows loading with STATUS_ENTRYPOINT_NOT_FOUND.
- Media: pinned FFmpeg libraries for demux/decode where required; WASAPI for Windows audio output; hardware decode through supported platform APIs when measurable and stable; SDL may be retained where it materially reduces input/window integration work.
- Android: Java server based on the pinned scrcpy server source; no persistent Android app installation.
- Device transport: adb executable and per-device serial targeting; dedicated ADB command runner with bounded timeouts and cancellation.
- Persistence: versioned JSON settings with atomic replace, schema migration, backup, and corruption recovery.
- Logging: structured rolling logs with redaction of PINs, device serials, IPs, and other sensitive values.
- Tests: Catch2 or GoogleTest for C++; Qt Test for UI/model behavior; scripted ADB fixtures; physical-device integration suite.

## 3. Toolchain validation status

- Qt Quick C++20/CMake/QML offscreen smoke passed under both UCRT64 and MINGW64 with Qt 6.12.1, GCC 16.2.0, CMake 4.5.1 and Ninja 1.13.2.
- The untouched scrcpy v5.1 host compiles under MINGW64, all 13 upstream tests pass, and native Windows version/help smoke checks pass (CI run 49079551636).
- UCRT64 compiled the host and passed 13 tests but failed native Windows loading with NTSTATUS 0xC0000139; it is not the selected runtime.
- MINGW64 is selected for the native v2 implementation. Package locking, third-party license/notice compliance, and release packaging remain required before distribution.

## 4. Module boundaries

- `app-shell`: process entry, single-instance guard, lifecycle, dependency composition.
- `ui`: QML pages, themes, device cards, settings, status and diagnostics views.
- `application`: use cases and session orchestration; no Qt widget dependencies.
- `device`: ADB discovery, mDNS, pairing, USB/Wi-Fi classification, identity and aliases.
- `session`: per-device state machine, reconnect policy, command serialization and cancellation.
- `media-protocol`: pinned scrcpy protocol implementation, tunnel setup, version negotiation and packet parsing.
- `video`: demux/decode, frame queue, renderer, orientation and frame pacing.
- `audio`: audio demux/decode, bounded jitter buffer, clock drift handling, WASAPI output and latency telemetry.
- `windows-platform`: global hotkeys, tray icon, power/session notifications, DPI, windowing and installer integration.
- `config`: schema versioning, migration, atomic persistence and profile management.
- `diagnostics`: structured logs, metrics, crash reports and support bundle export.
- `compat-scrcpy-process`: external official scrcpy backend used as baseline/fallback during migration.
- `legacy/v1`: frozen v1 implementation and installer assets.

## 5. Media and protocol strategy

The official scrcpy developer documentation describes a host client and an Android-side Java server, separate video/audio/control sockets, MediaCodec encoding on Android, FFmpeg decoding on the host, and an internal protocol that may change between versions. Therefore:
1. Pin an exact scrcpy source/server version for every native release.
2. Keep host and server artifacts version-matched.
3. Add protocol golden tests and packet fixtures before changing protocol code.
4. Reuse proven upstream components where licensing and architecture permit; retain upstream notices and comply with Apache-2.0 and all third-party licenses.
5. Never assume that changing the host language changes Android encoder limits or transport bandwidth.
6. Benchmark raw capture/transport, decode, audio output, and rendering separately to identify the actual bottleneck.

## 6. Audio pipeline

- One session owns one audio stream and one output endpoint.
- Use bounded queues; define overflow behavior explicitly (drop policy must favor low latency over unbounded backlog).
- Track packet arrival, decode time, queue depth, output latency, underruns, discontinuities and clock drift.
- Separate device capture/transport, decode, resampling and WASAPI render stages.
- Support a low-latency profile and a stable profile; do not hard-code a single buffer size for every device.
- Reconnection and video toggles must not accidentally create duplicate audio sessions.
- Multi-device audio mixing/routing is a separate explicit capability, not an accidental consequence of multiple scrcpy processes.

## 7. Video pipeline

- Expose codec, bitrate, maximum size and frame-rate settings only when supported by the connected device/server.
- Probe encoder/decoder support and validate requested modes; provide clear fallback reasons.
- Use hardware decoding when supported and beneficial; keep software decode as fallback.
- Measure decode-to-present latency, frame pacing, dropped frames and GPU/CPU utilization.
- Orientation changes must update layout without restarting audio.
- Native rendering is the default. Window embedding is optional and must be isolated behind a platform adapter.

## 8. Session and device lifecycle

Each device session uses explicit states:
`Disconnected -> Discovering -> Connecting -> Starting -> Streaming -> Recovering -> Stopping -> Disconnected`.
All transitions are serialized per device. A global application coordinator must not block unrelated device sessions. Manual stop suppresses automatic resurrection until the user starts again. Every ADB command must target an explicit serial. Timeouts, cancellation, process exit, socket closure and device removal must converge on deterministic cleanup.

## 9. Configuration and migration

- Define a new schema version and document every v1/v2 field mapping.
- Import v1 aliases, Wi-Fi targets, hotkeys, audio/video settings and window preferences.
- Never automatically import plaintext PINs without an explicit user choice; recommend re-entry and secure Windows Credential Manager storage.
- Preserve original files and create backups before migration.
- v1 and v2 must use separate install directories, mutex names, logs and settings directories.

## 10. Security

- Do not log PINs, pairing codes, tokens, full device identifiers or private IPs.
- Prefer Windows Credential Manager/DPAPI for secrets.
- Avoid mandatory administrator elevation. Request elevation only for a documented operation that requires it.
- Validate executable paths and quote process arguments safely; do not pass user-controlled shell fragments.
- Verify bundled binaries and publish hashes/signatures.
- Keep adb and scrcpy version provenance visible in diagnostics.

## 11. UI information architecture

- Dashboard: connected devices, transport, audio/video status, quick start/stop.
- Device detail: alias, USB/Wi-Fi state, signal/transport diagnostics, reconnect and pairing.
- Studio: screen preview, audio controls, orientation, fullscreen and window mode.
- Quality: codec, bitrate, resolution, FPS, audio profile and capability-aware presets.
- Shortcuts: conflict detection and editable global hotkeys.
- Diagnostics: live latency/queue/frame metrics, logs, environment and support bundle.
- Settings: startup behavior, tray behavior, privacy, paths, update channel and migration status.

## 12. Verification and performance gates

Establish baseline measurements before implementation. Use repeatable devices, cable, Wi-Fi network, screen content and output device. Record median, p95 and p99 where applicable. Required metrics:
- time to first audio/video;
- end-to-end audio latency and jitter;
- audio underruns/discontinuities;
- decode-to-present latency and dropped frames;
- sustained FPS and frame pacing;
- CPU/GPU utilization and memory;
- reconnect success rate and recovery time;
- startup/shutdown time and orphan process count.

No fixed 1000x promise is accepted. A performance claim is valid only when the same test protocol, hardware and workload demonstrate it.

## 12. Delivery and rollback

- Native v2 has a distinct executable identity, mutex, settings location and installer product code.
- Keep v1 package and launch entry untouched.
- Release native v2 as opt-in preview first.
- Promote native backend to default only after parity and performance gates pass.
- Keep external scrcpy backend available for at least one stable release after native promotion.
