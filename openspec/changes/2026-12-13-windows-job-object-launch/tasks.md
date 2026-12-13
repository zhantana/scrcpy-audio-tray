# Tasks

- [x] 1. Implement RAII Win32 handle and error wrappers.
- [x] 2. Implement Windows command-line quoting and Unicode environment block construction with unit tests.
- [x] 3. Implement suspended CreateProcessW launch with explicit inherited-handle allowlist.
- [x] 4. Create/configure Job Object before process execution; assign while suspended; fail closed on assignment failure.
- [x] 5. Implement concurrent stdout/stderr draining with bounded retention and deterministic teardown.
- [x] 6. Integrate the Windows backend into AdbRunner while retaining the non-Windows fallback.
- [x] 7. Extend helper to spawn a descendant and expose its PID for regression tests.
- [x] 8. Test timeout/cancellation kill both parent and descendant; test partial-init cleanup and quoting edge cases.
- [ ] 9. Run Windows CI and record exact commit, job logs and test results.
- [ ] 10. Verify the existing v1 and C# v2 trees remain unchanged.

## Implementation checkpoint (2026-12-13)

- Implemented the Windows backend in `src/native-v2/core/process/WindowsProcessRunner.cpp`: RAII handles, Unicode command-line quoting, sorted UTF-16 environment block, explicit inherited-handle allowlist, Job Object creation before process creation, suspended `CreateProcessW`, assignment before resume, concurrent stdout/stderr readers, bounded retention, timeout/cancellation and kill-on-job-close teardown.
- `AdbRunner` dispatches to this backend on Windows and retains the QProcess fallback on non-Windows. The obsolete post-start `WindowsJob::attach()` helper was removed.
- Extended the helper/tests for empty, quoted, Unicode and trailing-backslash arguments; bounded output; timeout/cancellation; invalid executable cleanup; and descendant termination on timeout/cancellation.
- Source and tests are pushed through commit `4807893ba0d63b4fa9667fffdad8eb2be0eaeb1a`. Windows CI is pending; implementation checkboxes 1–8 indicate code/test implementation only, not successful CI validation.
- Known boundary: Win32 `CreateProcessW` is synchronous and cannot be interrupted while inside the API. The startup deadline is checked immediately after it returns; runtime timeout/cancellation are actively enforced. Job assignment failure terminates the still-suspended process and never resumes it.
- Task 9 remains open until the CI run containing the complete implementation passes and its logs are recorded. Task 10 remains open pending legacy-tree comparison.
