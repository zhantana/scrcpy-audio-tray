# Proposal: Explicit asynchronous Android wireless debugging pairing

## Why

The native v2 discovery UI now shows ADB devices and advertised wireless debugging services, but users cannot yet initiate Android 11+ wireless debugging pairing or connect to a discovered service. The existing AdbClient already validates pairing endpoints, six-digit ASCII pairing codes and connect endpoints; the missing layer is safe asynchronous orchestration and explicit UI actions.

## Scope

- Add a dedicated asynchronous wireless-debugging operation path for adb pair and adb connect.
- Pairing requires explicit user submission of a pairing endpoint and six-digit code.
- Pairing code is transient: do not persist it, include it in logs/diagnostics, or echo it in UI results.
- After successful pairing, refresh discovery and let the user explicitly choose a discovered _adb-tls-connect._tcp service endpoint to connect.
- Connecting is a separate explicit action; pairing must never automatically connect.
- Execute ADB operations off the GUI thread, with cancellation, timeout and generation/request correlation.
- Refresh the device list after a successful connect; report ADB output/error without exposing pairing secrets.

## Non-goals

- No automatic discovery pairing or connection.
- No PIN/pairing-code persistence.
- No background auto-connect or reconnection.
- No session/stream start.
- No changes to legacy PowerShell or C# v2.
- No real-device acceptance claim until manually tested on Windows with Android Platform Tools and a phone.
