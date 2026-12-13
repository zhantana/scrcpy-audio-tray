# Tasks

- [ ] 1. Add OpenSpec contract for asynchronous ADB discovery, cancellation and generation handling.
- [ ] 2. Extend AdbClient version/devices/mDNS calls and AdbBinaryResolver probing to accept cancellation tokens.
- [ ] 3. Add immutable discovery snapshot/state types with explicit distinction between empty list and command failure.
- [ ] 4. Implement worker QObject and coordinator with owned QThread, cancellation, generation IDs and deterministic shutdown.
- [ ] 5. Wire AppController properties/invokable to the coordinator without running subprocess work on the GUI thread.
- [ ] 6. Update QML with refresh, discovering, error, empty and device-list states; preserve truthful session status.
- [ ] 7. Add fake-ADB and coordinator tests for cancellation, stale results, command failures, mDNS partial failure and shutdown.
- [ ] 8. Verify legacy v1 and C# v2 trees remain untouched.
- [ ] 9. Run Windows CI; record source SHA, build, verbose CTest, QML smoke and artifact.
- [ ] 10. Add manual Windows real-platform-tools/physical-device checklist; leave it open until executed on a real host.
