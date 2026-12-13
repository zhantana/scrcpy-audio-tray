# Phase 0 — Follow-up static audit

Date: 2026-12-13
Branch: `v2-native-architecture`

## Scope

This follow-up reviews the existing ADB process wrapper, device identity and deduplication, polling, scrcpy process lifecycle, secret persistence, keep-awake restoration, hotkey registration, installer behavior, and repository-level OpenSpec constraints. It is source inspection only; no Windows build, runtime test, device test, or benchmark was executed.

## Additional source-confirmed findings

| ID | Severity | Area | Finding | Consequence | Required direction |
|---|---|---|---|---|---|
| F-01 | Critical | ADB process boundary | `AdbClient.Run(string args)` passes a concatenated argument string to `ProcessStartInfo`; serials, addresses, pairing codes and shell fragments are interpolated into it. | Argument boundary and quoting are ambiguous; user-controlled values may alter command interpretation. | Use an executable path plus structured argument list; validate each domain value; isolate any required Android shell command behind typed builders. |
| F-02 | High | ADB process lifecycle | The runner has a fixed timeout, kills the process on timeout, and immediately returns without a cancellation token or a guaranteed process-tree teardown contract. | Callers cannot cancel long operations; child processes and output-drain completion are not explicitly supervised. | Add cancellation, deadline, process-tree termination, bounded output capture, and deterministic wait/dispose. |
| F-03 | High | Device identity | `DeviceService.MergeDuplicates` treats equal model names as evidence that mDNS and IP entries are the same device. | Two physically distinct phones of one model may be collapsed. | Model is display metadata only; deduplicate only with transport/service identity evidence. |
| F-04 | High | Device discovery | `AdbClient.DeviceInfo` contains only serial and model; mDNS parsing extracts an IPv4 address but discards service instance and endpoint metadata. | The application cannot robustly correlate pairing service, connect service, USB transport and IP transport. | Preserve ADB transport ID and mDNS service identity/endpoint metadata where available; retain raw discovery evidence for diagnostics. |
| F-05 | High | Audio recovery | `DevicePoller.CheckOtherScrcpy` compares global process-name counts against a baseline. | A user-launched scrcpy process or unrelated process lifecycle can trigger false recovery; ownership is not known. | Supervise only application-owned processes and use stream/session health signals. Never infer stream ownership from global process count. |
| F-06 | High | Session concurrency | Current application owns one `ScrcpyProcess` and one selected serial; device listing is not equivalent to independent simultaneous sessions. | UI may imply broader multi-device support than the runtime model provides. | State the initial concurrency contract explicitly; design per-device session boundaries before adding concurrency. |
| F-07 | High | Keep-awake recovery | `KeepAwake` persists one global backup file containing a timeout and no device identity; stale restoration depends on the currently selected serial. | If selection changes or more than one device is involved, the saved timeout may be restored to the wrong device or not restored to the original one. | Store a journal keyed by stable device identity, original value, applied value, operation ID and state; restore only the device/value pair owned by the operation. |
| F-08 | High | PIN security | `UnlockService` persists the PIN in a plaintext JSON file under the application directory. | Anyone with access to that file can read the credential; installation directory ACLs and backup behavior are not a secret vault. | Windows Credential Manager or DPAPI-protected per-user secret storage; explicit migration consent and redaction. |
| F-09 | Medium | Polling architecture | `DevicePoller` owns a WPF `DispatcherTimer` and Dispatcher. | Application/domain behavior depends on the presentation framework and is harder to test headlessly. | Move scheduling and event publication into UI-independent application services. |
| F-10 | Medium | Hotkey conflict | When pause and screen-toggle keys match, current registration silently disables screen-toggle after raising a notification. | Stored settings can remain invalid and behavior differs from a save-time validation contract. | Validate before persistence; report exact conflicting binding; preserve the last valid configuration. |
| F-11 | High | Configuration/data paths | Settings, aliases, PIN and keep-awake journal use `AppContext.BaseDirectory`. | User data is coupled to installation location and may be lost on upgrade/uninstall or fail under restricted install ACLs. | Separate binaries, user configuration, secrets, logs and transient session state under documented per-user/per-machine locations. |
| F-12 | High | Installer | Inno Setup copies scrcpy from a developer-specific absolute WinGet path and recursively deletes `{app}` on uninstall. | Clean builds are not reproducible; user data stored in the app directory can be deleted. | Use pinned dependency acquisition with hash verification; preserve user data by default and offer explicit removal separately. |
| F-13 | Medium | Process ownership | `ScrcpyProcess.Stop` attempts window close then kills the process, while event callbacks dispose and clear the process reference. | Races between stop, exit callbacks and restart require deterministic state-machine tests. | Introduce an owned-process supervisor with generation IDs, idempotent stop and exactly-once completion. |
| F-14 | Medium | Capability handling | Codec values are passed into scrcpy arguments without a device-side encoder capability probe in the application. | Unsupported combinations fail late or may not match the requested quality profile. | Probe capabilities, distinguish requested/negotiated/active settings and expose fallback reasons. |

## OpenSpec constraint conflict

The current `openspec/AGENTS.md` and `openspec/project.md` contain a hard rule to use only official scrcpy releases and not modify scrcpy source. The new native architecture and upstream-integration specification contemplate reusing or maintaining host-side upstream components under a pinned, documented patch policy.

These rules are not yet reconciled. This is an implementation blocker, not permission to patch upstream code. Before any source is vendored, forked or modified, a separate OpenSpec change must explicitly amend the project-level rule and define the allowed integration mode, licensing review, provenance, patch ownership and rollback. Until then, use official scrcpy as the only runnable backend and do not alter upstream source.

## Existing product-contract conflict

The authoritative `openspec/specs/phone-audio-bridge/spec.md` explicitly lists multi-device mixing as unsupported. The initial native quality draft previously described simultaneous sessions and configurable mixing as though that behavior were already approved. The quality specification has now been corrected: the first native release preserves the approved single-active-session contract unless a separate OpenSpec decision expands it; the internal session model should still be isolated enough to support a future extension. No multi-device mixing is approved by this audit.

## Product decisions still unresolved

1. Initial release concurrency: one active forwarding session with fast switching, or multiple simultaneous device sessions.
2. If concurrent sessions are approved: one selected audio output, mixed output, or per-device Windows output routing.
3. Whether startup auto-forwarding remains default-on or becomes a user preference.
4. Whether automatic PIN entry remains enabled by default and how migration consent is obtained.
5. Whether embedded mode remains supported after native rendering is available.
6. Windows release targets: Windows 10/11 x64 only, or ARM64 as well.

## Verification boundary

The above findings are confirmed by source inspection, not runtime reproduction. In particular, no claim is made that an exploit has been demonstrated, that a race has occurred in production, or that a specific phone has been incorrectly merged. These are code-level risks and required acceptance cases.

## Phase 0 status

Phase 0 remains **open**. Outstanding gates include:
- full scenario-to-test mapping for the authoritative and archived OpenSpec requirements;
- Windows build and self-test capture;
- clean installer build/install/uninstall validation;
- exact scrcpy release and protocol compatibility checks;
- physical Android baseline and reconnect measurements;
- resolution of product and upstream-source policy decisions.
