# Design: asynchronous ADB discovery

## Ownership and threading

- AppController owns one DeviceDiscoveryController for the lifetime of the application.
- DeviceDiscoveryController is a GUI-thread QObject and owns a QFutureWatcher for one immutable DiscoverySnapshot result.
- The worker is launched with QtConcurrent::run and captures only value inputs: configured ADB path, environment and a generation number. It must not capture or access QML objects or GUI-thread QObjects.
- Resolver probing, `adb start-server`, `devices -l`, `mdns services` and parsing all happen on the worker.
- The watcher delivers the completed value to the GUI thread. The controller then updates Q_PROPERTY values and emits change signals.
- Only one discovery future may be active. Refresh while active is coalesced into one pending refresh; after completion, run at most one additional pass.
- Controller destruction waits for the active future to finish before captured state can be destroyed. Every ADB command retains finite startup/runtime limits. No detached worker may outlive the controller.

## Snapshot

DiscoverySnapshot contains:
- whether a trusted ADB binary was found and its source/version;
- whether the ADB server start/attach command succeeded;
- parsed device records;
- parsed mDNS service records;
- bounded, sanitized diagnostics;
- an overall state and a monotonic observation timestamp.

Do not expose raw command output, pairing secrets, arbitrary environment contents or full local paths in QML diagnostics. Keep detailed diagnostics in logs only after applying path/secret redaction.

## State model

Use explicit states such as:
- `idle`: no discovery has been attempted;
- `discovering`: a worker is active;
- `ready`: ADB validated and commands succeeded, including a valid empty device list;
- `adb-not-found`: no candidate passed validation;
- `adb-error`: ADB server/discovery commands failed;
- `no-devices`: successful discovery with no device records and no mDNS services;
- `devices-found`: one or more device/service records are available.

Device authorization/connection state is a per-row field (e.g. device, offline, unauthorized), not an overall discovery error.

## Command sequence

1. Resolve ADB with AdbBinaryResolver using a configured path placeholder (empty until settings UI exists), process environment and PATH search.
2. If no binary validates, return adb-not-found with candidate diagnostics.
3. Construct AdbClient from the validated AdbBinaryInfo.
4. Call startServer; if it fails, return adb-error and preserve bounded error detail.
5. Call devices and mdnsServices. A failure of either command is recorded independently; a successful devices result must not be discarded solely because mDNS is unsupported/unavailable.
6. Parse successful outputs with AdbDeviceParser. Do not merge mDNS services into device rows without an explicit correlation.
7. Return immutable snapshot.

## QML surface

- Add `refreshing`, `discoveryStatus`, `discoveryMessage`, `deviceCount`, and `devices` properties to the application-facing controller.
- Device rows include stable identity key, display label, serial/service instance, transport, state and metadata needed for display. Never use model name as a unique key.
- Add a Refresh action disabled while the current run is active; if refresh is requested programmatically during an active run, coalesce it.
- Show per-device states and distinguish no devices from ADB not installed/invalid.
- Do not imply audio/video session availability.

## Error handling and resource bounds

- Keep finite ADB command timeouts and bounded stdout/stderr from AdbCommand.
- Limit displayed diagnostics to a small fixed number and bounded string length.
- No automatic retry loop; refresh is user-driven and one pending refresh may follow an active run.
- Worker exceptions are caught and converted to an adb-error snapshot; no exception crosses Qt signal boundaries.
- Application shutdown waits for the active future; do not use QThread::terminate or detached std::thread.

## Testing

- Fake adb.exe fixture modes should cover successful start-server/devices/mDNS, empty devices, unsupported mDNS, failed start-server and malformed records.
- Assert controller state changes occur on the GUI thread, the event loop remains responsive, duplicate refresh requests coalesce, and destruction does not leave a worker running.
- Existing process policy tests continue to verify the ADB server descendant is preserved.
- CI QML smoke confirms controller properties and refresh action can be bound without requiring a real phone.

## Manual acceptance gate

A Windows machine with the official Android SDK Platform Tools and a physical Android device must later verify real binary resolution, ADB server startup/persistence, USB authorization, `devices -l`, mDNS behavior, refresh, unplug/replug and application shutdown. CI fake fixtures do not satisfy this gate.
