# Phase 0 — Repository audit (initial static review)

Date: 2026-12-13

## Scope and evidence

Reviewed the public repository at:
- `main`: `3f0d13479b1cc56cc2dbdcbaf251f3821b40bcd2`
- `v1-stable`: `234ceddf5dae14e8fb90035a3fbee57f4969a5f2`
- `v2-rewrite`: `dc20973760f664a0a5f9aa1b1ef1a54d787167e6`
- Audit/design branch: `v2-native-architecture`

This is a static source/document review. The current environment cannot execute the Windows application, run dotnet/MSVC/Qt builds, attach a physical Android device, or collect latency measurements. Findings below distinguish source-confirmed observations from runtime hypotheses that require reproduction.

## 1. Repository and implementation inventory

### v1
- Main implementation: `legacy/v1/scrcpy-audio-tray.ps1`
- 3,164 lines and approximately 119 KB in the checked v2 snapshot.
- Approximately 45 top-level functions cover settings, Wi-Fi targets, notifications, hotkeys, Win32 interop, WinForms UI, window embedding, lock/PIN handling, keep-awake, ADB pairing/discovery, scrcpy lifecycle, audio recovery, transport switching and device menus.
- v1 assets and scripts are retained under `legacy/v1/`.

### Existing v2
- C#/.NET 8, WPF and Windows Forms tray integration.
- One application project: `src/PhoneAudioTray/PhoneAudioTray.csproj`.
- `App.xaml.cs`: 949 lines / approximately 32 KB in the checked snapshot; application startup, service composition, event wiring, device selection, session orchestration, retry, hotkeys, tray, settings and window lifecycle remain concentrated here.
- Separate service classes exist for ADB, device polling, device selection, screen/window behavior, unlock, keep-awake, hotkeys, tray, configuration and scrcpy process management.
- Media forwarding is still delegated to an external `scrcpy.exe`; there is no native host media engine in this branch.
- UI is WPF/XAML, not a modern multi-page studio/workbench interface.
- The project targets `net8.0-windows`, publishes single-file but `SelfContained=false`, and is configured for `win-x64`.
- Repository tree review did not reveal a dedicated test project or a GitHub Actions CI workflow. The archived OpenSpec reports a custom `--selftest` and a successful local `dotnet build`; these claims are not independently reproducible in this environment.

### Existing OpenSpec
The main spec is detailed about current functional behavior: audio forwarding, device discovery/selection, USB/Wi-Fi switching, pairing, mirroring, window embedding, unlock, auto-start, aliases, bad-connection cleanup, buffer/codec selection, hotkeys, orientation, window-size memory, window modes, diagnostics and tray interaction.
Historical OpenSpec changes document feature parity and runtime hardening. Their archived task checkboxes and summaries are historical assertions, not proof that current builds or all supported devices still pass.

## 2. Source-confirmed findings

| ID | Severity | Finding | Evidence / impact | Required action |
|---|---|---|---|---|
| A-01 | Critical architectural | Existing v2 is a WPF controller around an external scrcpy process, not a native media engine. | `ScrcpyProcess.Start/BuildArgs` starts `scrcpy.exe`; no demux/decode/render/audio output engine exists in app source. | Build a separately testable native backend; retain external scrcpy backend as baseline/fallback. |
| A-02 | High | Application orchestration remains concentrated in `App.xaml.cs`. | The 949-line App owns service construction, event wiring, lifecycle, retry, device switching, UI and tray orchestration. | Introduce application/use-case layer, session coordinator and explicit interfaces; keep UI out of device/media lifetimes. |
| A-03 | High | ADB process arguments are assembled as strings. | `AdbClient.Run(string args)`, `Shell(serial, cmd)`, `Connect(address)` and `Pair(address, code)` concatenate command text. | Use structured argument arrays/quoting and strict validation; never accept arbitrary shell fragments from UI. |
| A-04 | High | PIN is stored in plaintext JSON. | `UnlockService.SavePin` writes `device-pin.json`; project documentation explicitly says plaintext. | Move secrets to Windows Credential Manager or DPAPI; provide opt-in migration and never log secrets. |
| A-05 | High | Installer embeds a developer-machine absolute scrcpy path. | `build/installer-v2.iss` defines `ScrcpyDir` under `C:\Users\PC\AppData\Local\Microsoft\WinGet\Packages\...`. | Build from a pinned, verified dependency directory or download/pin official release in CI; fail fast if absent. |
| A-06 | High | v2 depends on a separately installed .NET 8 runtime. | `SelfContained=false`; README does not make runtime provisioning sufficiently explicit. | Decide framework-dependent vs self-contained deployment and validate clean Windows install. |
| A-07 | High | User settings are stored beside the executable. | `ConfigService`, `DeviceService` and `UnlockService` use `AppContext.BaseDirectory`. | Move mutable settings/logs/secrets to per-user AppData; support migration and backups. |
| A-08 | High | Uninstall removes the entire install directory. | Inno Setup uses `UninstallDelete: filesandordirs; Name: {app}`. With mutable data in the install directory, settings/PIN/aliases can be deleted. | Separate binaries from user data; uninstall must preserve user data by default and offer explicit data removal. |
| A-09 | High | Device duplicate detection can merge distinct same-model devices. | `DeviceService.MergeDuplicates` removes mDNS records based on matching model name when an IP record exists. Two physical devices with the same model can collide. | Use ADB transport identity / mDNS service endpoint correlation, not model name as identity. |
| A-10 | High | Audio-theft recovery uses global process counts. | `DevicePoller.CheckOtherScrcpy` counts all processes named scrcpy and compares a baseline. Unrelated user scrcpy instances can trigger false recovery. | Track owned process/session identity and actual stream ownership/health; do not infer ownership from process count. |
| A-11 | High | Cross-process window embedding is fragile. | `EmbedService` mutates styles, calls SetParent and retries MoveWindow; source comments acknowledge non-official use and fallback. | Make native child rendering the default; keep embedding optional/experimental behind a platform adapter. |
| A-12 | Medium | Device polling is coupled to WPF DispatcherTimer and application dispatcher. | `DevicePoller` owns DispatcherTimer and marshals service events to Dispatcher. | Use scheduler/event abstractions independent of UI framework; UI subscribes to typed events. |
| A-13 | Medium | Scrcpy options are mostly fixed and not capability-negotiated. | `BuildArgs` hardcodes output audio, output buffer and screen flags; UI offers codec choices without an encoder capability probe. | Probe device/server encoders and host decoders; expose supported options and report fallback reasons. |
| A-14 | Medium | Current app has no systematic performance telemetry. | Existing logs record selected events but not end-to-end latency, jitter, queue depth, frame pacing, dropped frames or CPU/GPU per session. | Add per-stage timestamps, bounded metrics and reproducible benchmark harness before optimization. |
| A-15 | Medium | Application uses process-name-based scrcpy ownership and one process for one selected device. | Current model selects a single serial and supervises one scrcpy process; multi-device listing is not simultaneous independent sessions. | Specify one-session-per-device and explicit audio routing/mixing semantics. |

## 3. Functional parity inventory

The following capabilities must be preserved or explicitly retired through an approved OpenSpec change:
1. Audio-only forwarding and audio+video forwarding.
2. Startup auto-connect, saved Wi-Fi target reconnect and bounded retries.
3. USB/Wi-Fi discovery, mDNS discovery, pairing, manual IP connect and remembered targets.
4. Device aliasing, manual device selection, USB preference, transport switching and invalid connection cleanup.
5. Per-device selection and clear handling of duplicate ADB transports.
6. Audio codec/buffer configuration and video codec/bitrate/FPS/max-size configuration.
7. Screen toggle without silently losing audio; scrcpy single-process audio/video constraint.
8. Global pause/media and screen-toggle hotkeys, hotkey conflict feedback and customization.
9. Tray icon, single-instance behavior, tray double-click behavior and hidden-window behavior.
10. Native-window and embedded-window modes, topmost, remembered portrait/landscape sizes, orientation changes, fullscreen and window resizing.
11. Auto wake/unlock, PIN prompt/forget flow, keep-awake backup/restore and power-state cleanup.
12. Device sleep detection, manual stop suppression, audio-path wake-up and recovery when another scrcpy session takes audio.
13. Corrupt configuration recovery, logging, diagnostics, installer, desktop/startup shortcuts and independent v1/v2 uninstall.

Parity must be measured against v1 behavior and the current authoritative OpenSpec, not only against current C# implementation. The current C# branch has historical feature-parity claims; those should be re-tested on current Android/Windows versions.

## 4. Dependency and scrcpy version findings

- Repository documentation and installer currently pin scrcpy 5.0.1.
- Official scrcpy release notes show 5.1 released on 2026-12-11. Changes include socket send timeouts, startup connection fixes, audio-capture failure cleanup, Android 17-related fixes and updated ADB/FFmpeg/SDL dependencies.
- Official 5.0.1 release notes specifically include H.265 hardware decoding fixes on Windows.
- The current official CLI documentation lists the project's key options such as `--audio-source`, `--audio-codec`, `--audio-buffer`, `--audio-output-buffer`, `--video-codec`, `--video-bit-rate`, `--max-fps`, `--max-size`, `--no-video`, `--no-window` and `--require-audio`. However, this does not substitute for checking the exact v5.0.1/v5.1 binary and its help output.
- v2 currently does not expose a structured hardware decoder selection or collect decoder telemetry. Do not assume an advertised codec can be encoded by every Android device.

Decision: add scrcpy 5.1 to the comparison matrix, but do not silently change the production dependency until regression tests pass. Pin server/client and bundled ADB versions as one tested set.

## 5. Architecture recommendation after audit

Adopt C++20 + Qt 6 / Qt Quick + CMake for the Windows desktop host, with:
- Qt/QML presentation only; no business/session/media logic in QML.
- C++ application/session core independent of UI.
- Native media pipeline developed in stages, reusing upstream scrcpy host components and pinned protocol/server code where licensing permits.
- Android server initially retained in Java because Android framework media capture and MediaCodec APIs are Java/Kotlin-facing; rewrite only if a measured requirement justifies NDK/JNI complexity.
- ADB runner with structured process arguments, cancellation, deadlines, per-device serial isolation and output draining.
- WASAPI audio output and a measured video decode/render backend.
- A compatibility adapter that launches official scrcpy while native backend is incomplete.
- No Rust/C split merely for novelty. Rust may be reconsidered for an isolated component only if a concrete safety or concurrency requirement justifies FFI cost.

## 6. Risks to validate before implementation

1. Confirm exact upstream scrcpy 5.0.1 and 5.1 source layout, protocol boundaries, license notices and build requirements.
2. Confirm whether to fork upstream host client or link selected upstream modules; protocol is internal and version-coupled.
3. Confirm Qt 6 module licensing and packaging obligations for the chosen distribution model.
4. Confirm Windows hardware decode path (D3D11VA/Media Foundation/FFmpeg) and renderer interop.
5. Confirm audio latency measurement method with a loopback/physical capture setup; do not infer end-to-end latency from configured buffer size.
6. Confirm Android version and OEM behavior matrix for playback capture, output capture, screen-off, unlock and wireless debugging.
7. Confirm whether multiple devices should stream simultaneously and whether audio is selected, mixed, or independently routed.
8. Confirm secure PIN migration behavior and whether the app truly requires elevation for any feature.

## 7. Not yet verified

- No Windows build was executed.
- No `--selftest` was executed.
- No installer was built or installed on a clean Windows profile.
- No physical Android device, USB cable or Wi-Fi network was tested.
- No audio/video latency, FPS, CPU/GPU, memory or reconnect benchmark was collected.
- No full protocol-level code review of upstream scrcpy has been completed.
- No Qt licensing review has been completed.

## 8. Phase 0 exit criteria

Phase 0 is not complete until:
- [ ] Every v1 behavior is mapped to a stable requirement and parity test.
- [ ] Existing v2 is built and run on Windows with logs and self-test captured.
- [ ] Exact scrcpy versions are tested and pinned.
- [ ] At least one representative physical Android device is used for baseline measurements.
- [ ] Device/Android/Windows matrix and acceptance thresholds are agreed.
- [ ] Critical security, data migration and installer decisions are specified.
