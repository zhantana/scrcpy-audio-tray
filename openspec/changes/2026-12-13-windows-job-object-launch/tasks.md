# Tasks

- [x] 1. Implement RAII Win32 handle and error wrappers.
- [x] 2. Implement Windows command-line quoting and Unicode environment block construction with unit tests.
- [x] 3. Implement suspended CreateProcessW launch with explicit inherited-handle allowlist.
- [x] 4. Create/configure Job Object before process execution; assign while suspended; fail closed on assignment failure.
- [x] 5. Implement concurrent stdout/stderr draining with bounded retention and deterministic teardown.
- [x] 6. Integrate the Windows backend into AdbRunner while retaining the non-Windows fallback.
- [x] 7. Extend helper to spawn a descendant and expose its PID for regression tests.
- [x] 8. Test timeout/cancellation kill both parent and descendant; test partial-init cleanup and quoting edge cases.
- [x] 9. Run Windows CI and record exact commit, job logs and test results.
- [x] 10. Verify this implementation work did not modify the existing v1 and C# v2 trees (GitHub compare evidence recorded below).

## Implementation checkpoint (2026-12-13)

- Implemented the Windows backend in `src/native-v2/core/process/WindowsProcessRunner.cpp`: RAII handles, Unicode command-line quoting, sorted UTF-16 environment block, explicit inherited-handle allowlist, Job Object creation before process creation, suspended `CreateProcessW`, assignment before resume, concurrent stdout/stderr readers, bounded retention, timeout/cancellation and kill-on-job-close teardown.
- `AdbRunner` dispatches to this backend on Windows and retains the QProcess fallback on non-Windows. The obsolete post-start `WindowsJob::attach()` helper was removed.
- Extended the helper/tests for empty, quoted, Unicode and trailing-backslash arguments; bounded output; timeout/cancellation; invalid executable cleanup; and descendant termination on timeout/cancellation.
- Source and tests are pushed through commit `4807893ba0d63b4fa9667fffdad8eb2be0eaeb1a`. Windows CI is pending; implementation checkboxes 1–8 indicate code/test implementation only, not successful CI validation.
- Known boundary: Win32 `CreateProcessW` is synchronous and cannot be interrupted while inside the API. The startup deadline is checked immediately after it returns; runtime timeout/cancellation are actively enforced. Job assignment failure terminates the still-suspended process and never resumes it.
- Task 9 remains open until the CI run containing the complete implementation passes and its logs are recorded. Task 10 remains open pending legacy-tree comparison.

## Protected-tree comparison (2026-12-13)

- Compared the previous recovery checkpoint `c49e713b83196db85759ca1c51296fb83ed91e50` with the current `v2-native-architecture` head using GitHub's compare endpoint.
- The 22 commits in this work interval changed only OpenSpec files and `src/native-v2/**`. No path under `legacy/**` or `src/PhoneAudioTray/**` was changed.
- This proves the current implementation workstream left the protected v1 and existing C# v2 source trees untouched. It is not a claim that every archived file is byte-identical to another historical branch such as `v2-rewrite`.

## Windows CI validation checkpoint (2026-12-13)

- Workflow run [49083593182](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49083593182) completed with conclusion `success`.
- Job: `150983877377`; checked-out source commit: `a0758489ea1813ad0d814131eb470b353935a0a4` on `v2-native-architecture`.
- Toolchain lock verification, CMake configure, application build, test build, CTest and QML offscreen smoke all completed successfully. Ninja completed all 51 build steps.
- CTest result: `1/1` test executable passed in 1.12 seconds. This executable includes the Windows-only timeout and cancellation descendant-process assertions, invalid-executable cleanup, and command-line quoting cases.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49083593182/artifacts/16663895071).
- The CI run validates compilation and execution on a hosted Windows Server 2025 MINGW64 runner. It does not replace a local desktop session, real ADB server/device test, WASAPI test, or physical phone-to-speaker acceptance test.
