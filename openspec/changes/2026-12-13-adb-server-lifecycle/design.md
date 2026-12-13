# Design: explicit ADB persistent-server exception

## Command contract

Add an enum to the structured command:
- TerminateTree (default): create a Job Object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE, assign the suspended process before resume, and terminate the full job on timeout/cancellation.
- PreservePersistentChildren: do not assign the invocation to a kill-on-close Job Object. Still create the client suspended, use the explicit inherited-handle allowlist, then resume. Timeout/cancellation terminates and waits for the direct client process only. A daemon intentionally launched by the trusted executable may continue.

The exception is set by the future ADB client adapter for its pinned adb.exe only. All other commands retain TerminateTree.

## Result semantics

- processTreeContained=true only when Job Object assignment succeeded before resume.
- Add persistentChildrenMayOutlive=true when the explicit preserve policy was selected.
- Portable QProcess fallback does not claim process-tree containment.

## Output and handle lifecycle

The runner continues to use separate stdout/stderr pipes and concurrent readers. The ADB server implementation must not retain the client invocation's output handles; this behavior must be verified against the exact pinned platform-tools build. If the server inherits either pipe, the runner could wait indefinitely for EOF even though the client exited. Do not hide this risk with an arbitrary short drain timeout.

## Test strategy

1. Keep default-policy tests proving timeout and cancellation terminate both parent and descendant.
2. Add a Windows-only test using the process helper's descendant mode with PreservePersistentChildren:
   - parent invocation is timed out;
   - parent exits;
   - descendant remains alive;
   - test opens and explicitly terminates the descendant to avoid leaking a process.
3. Assert result metadata distinguishes the preserve policy.
4. Later add an integration test against the pinned official adb.exe: when no server exists, run adb devices or adb start-server, verify the server remains reachable after the client process exits, and verify stdout/stderr readers reach EOF.
5. Keep the exception unavailable to arbitrary UI-supplied executable paths; the ADB adapter selects it only after resolving the configured trusted adb path.

## Risks

- ADB server launch details vary by platform-tools version; pin and test the exact binary.
- A detached child may inherit standard handles unless ADB explicitly clears inheritance. This can keep output pipes open. The real-ADB integration test is a release gate.
- A preserve policy weakens process-tree cleanup by design; misuse outside the ADB adapter is a correctness defect.

## Pipe-inheritance regression finding

The first preserve-policy CI fixture timed out because its detached child retained the captured stdout/stderr handles. The runner waited for EOF, as designed. The helper now clears the inherit flag on its standard handles before spawning the detached child, mirroring the official Windows ADB server launcher. This keeps the test focused on process lifetime policy while preserving the requirement that the real pinned ADB binary must prove its server does not retain invocation pipes.
