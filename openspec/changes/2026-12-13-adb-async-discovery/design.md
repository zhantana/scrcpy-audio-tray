# Design: Asynchronous ADB discovery

## Component boundary

`AppController` remains the QML-facing QObject. It owns a small `AdbDiscoveryCoordinator` whose public surface is signal/slot based. The coordinator owns the worker thread and the cancellation/generation state. The worker invokes the existing `AdbBinaryResolver`, `AdbClient` and pure `AdbDeviceParser`; these core types remain independent of QML and widgets.

## Threading and ownership

- A dedicated QThread hosts an ADB worker QObject. No ADB process call runs on the GUI thread.
- The coordinator increments a monotonically increasing request generation for every accepted refresh.
- Each request carries a shared cancellation token. A newer refresh or application shutdown sets the previous token before queuing further work.
- The worker passes the token through resolver probing, ADB version probing, device listing and mDNS listing into AdbRunner.
- The worker emits an immutable value snapshot tagged with its generation. The coordinator/AppController discards results whose generation is no longer current.
- Worker shutdown is explicit: cancel active work, request worker stop, wait for completion, then destroy thread-owned objects. No detached thread or callback may outlive the controller.
- ADB commands use the already validated executable and explicit serial/transport identity; model name remains presentation metadata only.

## Snapshot model

A discovery snapshot contains:
- generation and completion timestamp;
- validated ADB binary source/path/version metadata (path must be redacted in user-facing diagnostics where appropriate);
- parsed device records and mDNS service records;
- per-command success/failure and bounded diagnostic text;
- a top-level state: Idle, Discovering, Ready, or Error.

An unsuccessful `mdns services` query does not erase successful USB/Wi-Fi device results. Device-list failure is surfaced distinctly from a valid empty list. No result is interpreted as a connected forwarding session.

## UI contract

AppController exposes read-only properties for discovery state, status text, device count and a display-safe device summary. A refresh invokable starts discovery. QML displays loading/error/empty/list states without inventing a connected device or session. This step does not yet add connect/pair actions.

## Cancellation details

AdbRunner already accepts an atomic cancellation flag. Add optional cancellation propagation to AdbClient methods, the static ADB probe and AdbBinaryResolver::resolve so every subprocess in a discovery generation can be interrupted. Tokens must outlive the worker invocation and remain valid until the process runner returns. The Windows runner retains Job Object process-tree termination semantics; non-Windows fallback remains documented as best-effort parity, not equivalent Windows containment.

## Testing

Use fake adb.exe fixtures already used by the test target. Add tests for cancellation during initial version probe and later commands, resolver candidate fall-through, successful empty device list, same-model distinct identities, mDNS failure with valid devices, device-list failure, and stale generation rejection. Add coordinator lifecycle tests proving no callback after shutdown and no overlapping active worker request.

## Risks and boundaries

- QThread shutdown can block until a process runner observes cancellation; every command therefore needs bounded startup/runtime timeouts.
- ADB daemon persistence is intentional only after binary validation. A cancelled persistent command must not kill the shared daemon; only the owned adb client process tree is terminated according to its process policy.
- Fake ADB fixtures cannot establish behavior of real Windows platform-tools, server persistence, USB drivers, Wi-Fi discovery or Android devices.
