# Design: Explicit asynchronous wireless debugging pairing

## User flow

1. User opens Wireless debugging controls.
2. User enters the pairing endpoint shown by Android Developer options (host and pairing port) and the six-digit pairing code.
3. User explicitly submits Pair. The app validates input locally and invokes adb pair <endpoint> <code> on the ADB worker thread.
4. The pairing code is cleared from the UI immediately after submission and is never written to logs, settings, diagnostics, OpenSpec, crash details or test failure messages.
5. On successful pairing, discovery refreshes. Pairing does not imply that a transport connection is active.
6. User chooses an advertised _adb-tls-connect._tcp service from the mDNS list and explicitly clicks Connect.
7. The app invokes adb connect <service-endpoint> asynchronously. On success it refreshes adb devices -l and displays the resulting transport state.
8. Disconnect remains a separate explicit action and is not included unless a later change adds a safe, identity-scoped workflow.

## Architecture

- Add a dedicated AdbWirelessOperationCoordinator with an owned worker thread and typed operation result.
- The UI thread validates basic form state and submits a request; worker thread uses the validated AdbClient instance.
- Pairing request carries endpoint and a short-lived code only in memory. Clear local QString storage immediately after the command completes; do not interpolate the code into error strings.
- The runner's bounded stdout/stderr result may contain arbitrary child output. For pair operations, only expose a sanitized status and generic failure summary; do not surface raw command lines or arguments.
- Operation IDs suppress stale completion updates. A second pair/connect request while one is active is rejected or queued deterministically; do not silently overlap ADB operations.
- Cancellation uses the existing AdbRunner cancellation token and process-tree policy. ADB commands keep the established shared-server persistence policy.
- On pair success, request a discovery refresh; do not issue adb connect.
- On connect success, request a discovery refresh. The mDNS service endpoint is passed as one literal argument after endpoint validation.
- Only endpoints parsed from the current successful mDNS snapshot are eligible for the UI Connect action; manual connect is not exposed in this first increment.

## UI and secret handling

- Pairing code field uses password echo mode and has no settings binding.
- Clear the field as soon as the user submits; disable duplicate submission while an operation is active.
- No clipboard integration, telemetry, analytics or logging of the code.
- Show only generic success/failure status and sanitized ADB diagnostics. Never display raw pair command arguments.
- Distinguish “paired” (ADB pairing command succeeded) from “connected” (a device appears in adb devices -l).

## Tests

- Fake ADB records command argument order but must not print pairing code into test logs; assert only that the process received the expected argument and that the surfaced result is redacted.
- Validate invalid endpoint/code is rejected before launch.
- Verify pair success triggers discovery refresh but never connect.
- Verify explicit connect invokes only the selected currently advertised endpoint.
- Verify operation cancellation, duplicate-submit behavior, stale operation suppression and UI secret clearing.
- Windows MINGW64 Release CI, CTest and QML offscreen smoke.
- Manual Android wireless debugging pairing/connect remains a separate acceptance gate.

## Residual secret exposure

The pairing code must not be persisted, logged, added to diagnostics, or displayed after submission. However, this implementation invokes the Android Platform Tools CLI, so the code necessarily appears as a process argument while the adb pair process is running and may be observable to sufficiently privileged local process-inspection tools. QString/QProcess copies also mean the app cannot claim guaranteed secure-memory zeroization. The UI must clear its field promptly and the worker must release its request copy after completion, but this is best-effort lifetime reduction, not cryptographic erasure. This limitation must be documented in user-facing security notes before pairing ships.
