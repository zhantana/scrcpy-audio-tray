# Tasks

- [ ] 1. Add the OpenSpec contract before implementation.
- [ ] 2. Expose parsed mDNS services through a NOTIFY-backed AppController property.
- [ ] 3. Render mDNS service instance/type/endpoint separately from ADB device records.
- [ ] 4. Distinguish mDNS query failure from successful empty service results.
- [ ] 5. Add focused model/UI tests without implying pairing or connection.
- [ ] 6. Run Windows MINGW64 Release CI and record exact source SHA, CTest, QML smoke and artifact.
- [ ] 7. Verify v1 and C# v2 protected trees remain untouched.
- [ ] 8. Leave real Wi-Fi debugging discovery as a manual host/device validation gate.

## Safety and behavior boundary

This change is read-only discovery visibility. It must not execute `adb pair`, `adb connect`, `adb disconnect`, or start a media session.
