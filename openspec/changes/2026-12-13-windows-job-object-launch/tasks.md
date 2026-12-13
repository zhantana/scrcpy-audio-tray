# Tasks

- [ ] 1. Implement RAII Win32 handle and error wrappers.
- [ ] 2. Implement Windows command-line quoting and Unicode environment block construction with unit tests.
- [ ] 3. Implement suspended CreateProcessW launch with explicit inherited-handle allowlist.
- [ ] 4. Create/configure Job Object before process execution; assign while suspended; fail closed on assignment failure.
- [ ] 5. Implement concurrent stdout/stderr draining with bounded retention and deterministic teardown.
- [ ] 6. Integrate the Windows backend into AdbRunner while retaining the non-Windows fallback.
- [ ] 7. Extend helper to spawn a descendant and expose its PID for regression tests.
- [ ] 8. Test timeout/cancellation kill both parent and descendant; test partial-init cleanup and quoting edge cases.
- [ ] 9. Run Windows CI and record exact commit, job logs and test results.
- [ ] 10. Verify the existing v1 and C# v2 trees remain unchanged.
