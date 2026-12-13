# Tasks

- [x] 1. Add the OpenSpec contract before implementation.
- [x] 2. Expose parsed mDNS services through a NOTIFY-backed AppController property.
- [x] 3. Render mDNS service instance/type/endpoint separately from ADB device records.
- [x] 4. Distinguish mDNS query failure from successful empty service results.
- [x] 5. Add focused model/UI tests without implying pairing or connection.
- [ ] 6. Run Windows MINGW64 Release CI and record exact source SHA, CTest, QML smoke and artifact.
- [x] 7. Verify v1 and C# v2 protected trees remain untouched (GitHub compare from `d5704b7246c810e6add8711d0fd9c23d0b145a14` to implementation head `89c730c7714d5606602b5005393ad3c1438d69da` shows only this OpenSpec change and `src/native-v2/**`; no `legacy/**` or `src/PhoneAudioTray/**` paths changed).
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

## Protected-tree audit

The GitHub compare from the branch checkpoint immediately before this change (`d5704b7246c810e6add8711d0fd9c23d0b145a14`) to implementation source `89c730c7714d5606602b5005393ad3c1438d69da` contains only this OpenSpec change and `src/native-v2/**`. No v1 legacy or C# v2 paths were modified.
