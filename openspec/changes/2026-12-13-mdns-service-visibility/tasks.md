# Tasks

- [x] 1. Add the OpenSpec contract before implementation.
- [x] 2. Expose parsed mDNS services through a NOTIFY-backed AppController property.
- [x] 3. Render mDNS service instance/type/endpoint separately from ADB device records.
- [x] 4. Distinguish mDNS query failure from successful empty service results.
- [x] 5. Add focused model/UI tests without implying pairing or connection.
- [ ] 6. Run Windows MINGW64 Release CI and record exact source SHA, CTest, QML smoke and artifact.
- [ ] 7. Verify v1 and C# v2 protected trees remain untouched.
- [ ] 8. Leave real Wi-Fi debugging discovery as a manual host/device validation gate.

## Safety and behavior boundary

This change is read-only discovery visibility. It must not execute `adb pair`, `adb connect`, `adb disconnect`, or start a media session.

## Implementation checkpoint

- AppController exposes `discoveredServices` and `mdnsStatus` as read-only, NOTIFY-backed properties.
- Each parsed service is mapped to service instance, service type and endpoint.
- QML now displays advertised wireless debugging services in a separate list from `adb devices -l` device records.
- mDNS failure is displayed as “Wireless service query unavailable”; a successful empty result is displayed separately.
- The UI is read-only. No pairing/connect/disconnect/session command was added.
- Added AppController model tests for service-field mapping, successful service results, mDNS query failure and successful empty results. Windows CI is pending.
