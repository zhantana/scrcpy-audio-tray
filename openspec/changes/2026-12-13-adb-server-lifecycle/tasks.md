# Tasks

- [x] 1. Add an explicit ProcessTreePolicy to AdbCommand, defaulting to TerminateTree.
- [x] 2. Add persistentChildrenMayOutlive result metadata and document its meaning.
- [x] 3. Update the Windows backend so TerminateTree assigns the Job Object before resume and PreservePersistentChildren skips Job Object assignment but still owns/terminates the direct client process.
- [x] 4. Keep non-Windows behavior honest: no claim of process-tree containment.
- [x] 5. Add Windows regression tests proving the preserve policy leaves a descendant alive on timeout and cancellation; each test explicitly cleans up its fixture.
- [x] 6. Keep existing default-policy descendant timeout/cancellation tests passing.
- [x] 7. Update ADB process OpenSpec requirements and record the official ADB server-launch rationale.
- [x] 8. Run Windows CI and record source SHA, job, test output and artifact.
- [ ] 9. Add a later real-platform-tools integration gate for ADB server persistence and pipe EOF.

## Implementation checkpoint (2026-12-13)

- Added ProcessTreePolicy to AdbCommand. TerminateTree remains the default; PreservePersistentChildren is an explicit opt-in.
- Added AdbResult.persistentChildrenMayOutlive. processTreeContained remains true only after successful pre-resume Job Object assignment.
- WindowsProcessRunner creates/assigns a kill-on-close Job Object only for TerminateTree. PreservePersistentChildren still launches suspended with the restricted handle allowlist, but skips Job Object assignment and terminates only the direct invocation on timeout/cancellation.
- Added a Windows-only fixture test that times out a parent, proves its descendant remains alive under PreservePersistentChildren, then explicitly terminates the fixture. Existing default-policy descendant-kill tests remain in place.
- Updated the ADB process OpenSpec requirement. The exception is reserved for the trusted, pinned adb.exe adapter; it must not be exposed to arbitrary UI-supplied executable paths.
- Rationale source: Android platform-tools Windows server startup uses a detached child process. The current implementation also manages inherited standard handles while launching that server: https://android.googlesource.com/platform/packages/modules/adb/+/e2d3677cc2239a8530d33e3c5e24e65fff096801/adb.cpp and https://android.googlesource.com/platform/packages/modules/adb/+/ac561557/adb.cpp.
- Code/test implementation is pushed through commit `bf3733acc782fc726267b3d599278f004d369600`. Windows CI is pending. Task 8 remains open; task 9 remains a later integration gate against the pinned real ADB binary because its stdout/stderr handle behavior must be verified.

- Added the cancellation counterpart in commit `404ff57b14008b66cbfb20013f65f08a4da0aab0`; CI run 49084102296 is pending.

## First Windows CI result and fixture correction (2026-12-13)

- CI run [49083985827](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49083985827), source commit `bf3733acc782fc726267b3d599278f004d369600`, compiled successfully but CTest failed after 61.18 seconds.
- The preserve-child fixture's detached descendant retained the parent's captured stdout/stderr pipe handles. The runner correctly waited for EOF rather than discarding output or using an arbitrary drain timeout; the test fixture therefore did not model the ADB server's handle-isolation behavior.
- Corrected the helper to clear the inherit flag on its standard handles before creating the detached persistent child, matching the Windows ADB server launcher behavior. Fix commits: `28cf30ed00554bdc1268d5c9836af0564340829b` and `4a74657eda706999bc390c15662bbee6bd8e3466`.
- Latest validation run [49084256146](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084256146) is pending. Task 8 remains open until the corrected timeout and cancellation tests pass.
- Reduced the fixture descendant lifetime to 10 seconds and set the native CTest suite timeout to 20 seconds so a future pipe-inheritance regression cannot stall CI for a full minute (commits `a678b927c245eac5948435fa2206c3075a45809c`, `2acf4ca5dd07ae197129f279dc75c267c8a8d4c1`).
- The helper now fails immediately if any standard handle cannot be made non-inheritable, instead of silently proceeding with an invalid fixture (commit `e122abc1f793a53f8293ed9a8e59c2e53086296f`).

## Successful handle-isolation CI checkpoint (2026-12-13)

- Windows CI run [49084256146](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084256146) checked out helper commit `4a74657eda706999bc390c15662bbee6bd8e3466` and completed successfully.
- The build completed all 51 Ninja steps; CTest passed `1/1` in 1.95 seconds; QML offscreen smoke and evidence upload also succeeded.
- The fixture's persistent descendant survived the client timeout and was explicitly terminated by the test. Default TerminateTree timeout/cancellation descendant tests passed in the same test executable.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084256146/artifacts/16664075314).
- Later fixture-hardening commits add explicit failure when handle isolation cannot be set, reduce the fixture lifetime, and add a 20-second CTest timeout. Run 49084397838 validates the strict handle-isolation check; its result is still pending.
- A second run, [49084102296](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084102296), checked out the cancellation-test commit before the handle-isolation fixture fix. CTest failed after 121.23 seconds, consistent with both timeout and cancellation cases waiting for the detached fixture's 60-second inherited pipe handles. The corrected helper commit is covered by successful run 49084256146.

## Final Windows CI checkpoint (2026-12-13)

- Workflow run [49084397838](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084397838) completed successfully on source commit `e122abc1f793a53f8293ed9a8e59c2e53086296f`.
- Job: `150986405805`. Toolchain verification, CMake configure, application build, test build, CTest and QML offscreen smoke all succeeded.
- Ninja completed all 51 build steps. CTest passed `1/1` in 1.99 seconds (2.00 seconds total). The test executable includes both persistent-child timeout and cancellation cases, strict handle-inheritance setup, and explicit fixture cleanup.
- Evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49084397838/artifacts/16663877189).
- This closes the code/CI task for the explicit child-lifetime policy. Task 9 remains open: real ADB server persistence and stdout/stderr EOF must still be tested against the exact pinned Windows platform-tools binary on a Windows host.
