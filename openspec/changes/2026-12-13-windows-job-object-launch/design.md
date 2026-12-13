# Design: race-free Windows process-tree containment

## Selected launch sequence

The Windows backend will own process creation instead of using QProcess for the critical launch path:

1. Validate executable, argument list, working directory, environment and limits.
2. Build a correctly quoted Unicode command line using Windows C runtime argument-quoting rules; pass the executable separately as lpApplicationName. Never invoke a shell.
3. Create non-inheritable parent pipe handles and inheritable child-side standard handles. Use STARTUPINFOEX with PROC_THREAD_ATTRIBUTE_HANDLE_LIST so only the intended child handles are inherited.
4. Create a Job Object and set JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE before launching.
5. Call CreateProcessW with CREATE_SUSPENDED and EXTENDED_STARTUPINFO_PRESENT.
6. Assign the still-suspended process to the Job Object. If assignment fails, terminate the suspended process, wait for it, close all handles, and return an explicit containment failure. Do not resume it.
7. ResumeThread only after successful assignment; close the primary thread handle.
8. Drain stdout and stderr concurrently using dedicated reader threads or overlapped I/O. Retain at most configured bytes per stream while continuing to drain until EOF.
9. Enforce monotonic startup/runtime deadlines and cancellation. Termination closes or terminates the Job Object, waits for process exit, drains remaining pipe data, then closes handles.

## Ownership and error handling

- Introduce an RAII wrapper for HANDLE values with explicit ownership transfer.
- Job Object lifetime belongs to one invocation. Closing it is the final tree-kill safety net.
- The process handle, primary thread handle, job handle and pipe handles must be closed on every path.
- A successful job assignment sets processTreeContained=true; every other path leaves it false.
- If job creation/assignment fails, fail closed: terminate the suspended child rather than resume an uncontained process.
- Reader threads must not block forever after termination; pipe closure and process teardown must unblock them.
- Preserve stdout/stderr separately and keep draining after retention limits are reached.
- Use Windows APIs with Unicode entry points and explicit error-code reporting.

## Portable behavior

- Keep a non-Windows QProcess implementation behind platform guards.
- Do not claim equivalent process-tree containment on platforms where it is not implemented.
- Keep AdbRunner's structured argument interface and result semantics stable.

## Test strategy

- Extend ProcessTestHelper with a mode that starts a long-lived descendant and reports its PID through a controlled channel.
- Verify that after timeout/cancellation both parent and descendant are no longer running.
- Add test seams for deterministic Job Object assignment failure where feasible; do not rely on inducing random OS failures.
- Retain argument-boundary, metacharacter, output-cap, drain, timeout and cancellation tests.
- Add tests for invalid executable, startup failure and cleanup after partial initialization.

## Risks

- Windows command-line quoting differs from shell quoting; test empty arguments, spaces, quotes, trailing backslashes and Unicode.
- Pipe deadlocks are possible if either stream is not drained concurrently.
- Job Object assignment may be restricted by an enclosing job or process policy; fail closed and surface the reason.
- Windows process creation and pipe handling require careful synchronization; keep this code isolated from UI threads.

## Implementation note

The Windows backend is implemented in `WindowsProcessRunner.cpp` and wired through `AdbRunner`. The test helper now creates a long-lived descendant, and Windows-only tests assert that timeout and cancellation terminate that descendant as well as the root process. Invalid-executable coverage exercises cleanup after pipes, the attribute list and the Job Object have been prepared. These tests are awaiting the current Windows CI run; implementation is not yet considered validated until that run passes.
