# Proposal: race-free Windows process-tree containment

## Why

The current ADB runner starts a child with QProcess and only then opens its PID and assigns it to a Windows Job Object. A child can create descendants before assignment, so those descendants may remain outside the job. The current implementation must not claim reliable process-tree cleanup.

## Scope

Replace the Windows process-start path with a native launcher that creates the process suspended, assigns it to a kill-on-job-close Job Object, and resumes its primary thread only after successful containment. Preserve the structured AdbCommand/AdbResult contract and keep the portable non-Windows path separate.

The launcher must also provide bounded stdout/stderr capture, continuous pipe draining, startup and execution timeouts, cancellation, deterministic handle cleanup, and explicit containment status. No shell command construction is permitted.

## Non-goals

- Device discovery, ADB server lifecycle, or Android protocol changes.
- Changing the public ADB command model beyond fields required for safe process creation.
- Claiming complete containment if job creation or assignment fails.
- Replacing the GUI/session architecture.

## Acceptance

- The child is never allowed to execute user code before successful Job Object assignment.
- A regression helper spawns a descendant; timeout/cancellation terminates both parent and descendant.
- Tests cover launch failure, job assignment failure, stdout/stderr drain, output caps, timeout, cancellation, and handle cleanup.
- CI passes on supported Windows toolchain; manual Windows verification remains separately recorded.
