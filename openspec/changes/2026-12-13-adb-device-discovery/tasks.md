# Tasks

- [ ] 1. Define AdbBinaryInfo and trusted ADB executable validation/version parsing.
- [ ] 2. Implement AdbClient command construction using structured QStringList arguments.
- [ ] 3. Ensure the trusted adb.exe adapter selects PreservePersistentChildren and generic commands retain TerminateTree.
- [ ] 4. Implement pure parser for adb devices -l records and diagnostics.
- [ ] 5. Implement pure parser for adb mdns services preserving service instance and endpoint.
- [ ] 6. Implement strict host:port, pairing-code and serial validators.
- [ ] 7. Add fixture-based tests for parser, validators and command argument boundaries.
- [ ] 8. Integrate device discovery snapshot with DeviceIdentity without model-name merging.
- [ ] 9. Run Windows CI and record exact source SHA, job logs, CTest output and artifact.
- [ ] 10. Add manual real-platform-tools integration checklist for ADB server persistence and pipe EOF; do not mark complete until run on Windows.
- [ ] 11. Keep UI disconnected state truthful until the asynchronous coordinator is implemented and verified.
