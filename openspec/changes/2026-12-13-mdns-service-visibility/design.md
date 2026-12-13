# Design: ADB mDNS service visibility

## Data flow

`AdbDiscoverySnapshot.mdnsServices` remains the authoritative parsed result. AppController converts each service into a QVariantMap containing serviceInstance, serviceType and endpoint, exposes it through a NOTIFY-backed read-only Q_PROPERTY, and QML renders it in a separate section.

## UI semantics

- The existing Devices list continues to represent records returned by `adb devices -l`.
- A new Wireless debugging services list represents records returned by `adb mdns services`.
- An advertised service is not a connected device. The UI must label it as an available service and must not imply that it is paired or connected.
- When mDNS query failed, show an explicit optional-discovery-unavailable message; do not show a misleading empty-success state.
- Refresh/cancel remains shared with the discovery coordinator.

## Layout

Expand the device panel and divide its vertical space between device records and mDNS services. Both lists are independently scrollable, bounded by the panel layout, and use concise labels so long endpoints are elided rather than overflowing.

## Validation

- Add AppController-level assertions or focused model tests for service-field mapping and empty/error states where practical.
- Keep coordinator parser/failure tests.
- Run Windows MINGW64 Release build, CTest and QML offscreen smoke.
- Real Android wireless debugging remains a manual validation gate.
