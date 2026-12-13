# Tasks

- [ ] 1. Add immutable discovery snapshot and explicit state model.
- [ ] 2. Implement single-flight asynchronous discovery using QtConcurrent/QFutureWatcher; keep all ADB work off the GUI thread.
- [ ] 3. Resolve ADB, start/attach server, collect devices and mDNS independently, parse records and preserve bounded diagnostics.
- [ ] 4. Integrate discovery controller into AppController and expose truthful QML properties.
- [ ] 5. Add refresh action, device list and distinct no-device/unauthorized/offline/error states.
- [ ] 6. Extend fake ADB fixtures and tests for success, empty list, command failures, unsupported mDNS, coalescing and safe shutdown.
- [ ] 7. Run Windows CI build, CTest and QML smoke; record exact source SHA and artifact.
- [ ] 8. Fetch OpenSpec and source files from remote branch to verify committed state.
- [ ] 9. Complete manual Windows Platform Tools + physical-device integration checklist (separate acceptance gate; do not claim from CI).

## Constraints

- Only modify `v2-native-architecture`.
- No real-device or local Windows validation claim without user-run evidence.
- Do not implement pairing/connect controls or audio/video sessions in this change.
- Keep ADB runtime unbundled; do not download or install SDK components.
