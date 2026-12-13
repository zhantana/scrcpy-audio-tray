# Native v2 quality and acceptance specification

## Requirement: Version-pinned media backend

The application MUST pin compatible host and Android server versions and MUST expose the active versions in diagnostics.

### Scenario: Backend version mismatch
- WHEN host and Android server protocol versions do not match
- THEN the session MUST fail with an actionable diagnostic
- AND it MUST NOT continue with undefined protocol behavior.

### Scenario: Compatibility backend
- WHILE the native backend is incomplete or fails its compatibility gate
- THE application MUST allow the official scrcpy process backend to be selected as a fallback.

## Requirement: Capability-aware media configuration

The application MUST distinguish requested media settings from device-supported settings.

### Scenario: Unsupported encoder
- WHEN a requested codec or encoder is not supported by the connected device
- THEN the application MUST explain the unsupported capability
- AND offer a tested fallback without silently claiming the requested mode is active.

### Scenario: Hardware decoder fallback
- WHEN hardware decoding is unavailable or fails
- THEN the application MUST use a supported fallback if configured
- AND expose the actual decoder path in diagnostics.

## Requirement: Bounded low-latency audio pipeline

Each device audio session MUST use bounded queues and expose queue depth, underruns, discontinuities, decode time and output latency.

### Scenario: Sustained input overload
- WHEN incoming audio exceeds processing capacity
- THEN queue growth MUST remain bounded
- AND the pipeline MUST apply a documented low-latency overflow policy.

### Scenario: Session stop or device removal
- WHEN an audio session stops or its device disconnects
- THEN all associated streams, buffers and output resources MUST be released
- AND a later session MUST NOT receive stale audio.

## Requirement: Deterministic device identity and isolation

Every ADB operation MUST target an explicit device identity. Model name alone MUST NOT be used as a unique device key.

### Scenario: Two same-model devices
- WHEN two connected devices report the same model name
- THEN both devices MUST remain independently selectable
- AND mDNS/USB duplicate merging MUST require stronger identity evidence.

### Scenario: Session concurrency follows the approved product contract
- GIVEN the authoritative product specification currently excludes multi-device audio mixing and does not yet approve simultaneous forwarding sessions
- WHEN the first native v2 release is implemented
- THEN it MUST preserve the approved single-active-session behavior unless a separate OpenSpec decision explicitly expands concurrency
- AND its internal session boundary MUST isolate device identity, cancellation, diagnostics and cleanup so future concurrency does not require rewriting the device/session core
- AND it MUST NOT mix audio from multiple devices or imply that simultaneous sessions are supported before that capability is specified and tested.

## Requirement: Secret and user-data protection

PINs and other secrets MUST NOT be stored in plaintext configuration files or logs.

### Scenario: PIN persistence
- WHEN a user chooses to save a PIN
- THEN it MUST be protected using Windows Credential Manager or DPAPI
- AND migration from plaintext MUST require an explicit safe migration path.

### Scenario: Uninstall
- WHEN the user uninstalls v2
- THEN application binaries MAY be removed
- BUT user settings, aliases and logs MUST be preserved by default unless the user explicitly chooses to remove them.

## Requirement: Reproducible installer

The release build MUST NOT depend on a developer-specific absolute path or an unpinned local package installation.

### Scenario: Clean build agent
- WHEN the installer is built on a clean Windows CI agent
- THEN all required dependencies MUST be obtained from pinned and verifiable inputs
- AND the build MUST fail clearly if a dependency hash/version does not match.

## Requirement: Observable performance

The application MUST record per-session performance metrics without unbounded memory growth.

### Scenario: Benchmark run
- WHEN a benchmark scenario runs
- THEN the report MUST include time-to-first-audio/video, audio latency and jitter, audio underruns, decode-to-present latency, FPS, dropped frames, CPU/GPU utilization, memory, reconnect time and test environment.

### Scenario: Performance claim
- WHEN a performance improvement is reported
- THEN it MUST compare the same device, host, connection, content and test protocol against a recorded baseline
- AND report median and tail latency rather than a single best sample.

## Requirement: UI and session isolation

The UI MUST NOT own or block media/device session lifetimes.

### Scenario: UI interaction during ADB delay
- WHEN an ADB operation is delayed or times out
- THEN the UI MUST remain responsive
- AND cancellation and timeout status MUST be visible.

### Scenario: UI shutdown
- WHEN the application exits
- THEN all owned sessions MUST stop deterministically
- AND no orphan processes, sockets or device-side services may remain.
