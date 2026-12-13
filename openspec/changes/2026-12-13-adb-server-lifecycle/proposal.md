# Proposal: preserve the Windows ADB server lifecycle

## Problem

The native Windows process runner now uses a kill-on-close Job Object for commands that require strict process-tree ownership. The Windows ADB client is special: when no ADB server is running, an ordinary client command can launch a detached, long-lived ADB server process. If that client is assigned to a per-invocation Job Object, the server is also contained and is terminated when the client invocation ends.

This would make otherwise successful commands repeatedly destroy and recreate the shared ADB server.

## Decision

Add an explicit child-process policy to the structured command contract:
- TerminateTree remains the default for ordinary helper and owned processes.
- PreservePersistentChildren is used only for the trusted, pinned adb.exe client, whose daemon child is an intentionally persistent service.

Both policies retain structured arguments, suspended process creation, restricted handle inheritance, bounded output and direct-process timeout/cancellation. The preserve policy deliberately does not assign the invocation to a kill-on-close Job Object; it reports that descendants may outlive the invocation.

## Goals

1. Keep the ADB server alive after an ADB client command exits.
2. Preserve strict process-tree teardown as the default for ordinary processes.
3. Make the exception explicit, observable and limited to the ADB client integration.
4. Test that the persistent-child policy leaves a helper descendant alive while still terminating the client process, and that the test cleans up its fixture.

## Non-goals

- Treating arbitrary user-supplied executables as trusted persistent-service launchers.
- Allowing scrcpy, media workers or generic helper processes to escape process-tree ownership.
- Claiming real platform-tools compatibility before testing against the pinned Windows ADB binary.

## Acceptance

- The default policy continues to pass timeout/cancellation descendant-kill tests.
- The persistent-child policy kills only the invocation process and leaves the test descendant alive until the test explicitly terminates it.
- AdbResult distinguishes contained process trees from invocations that may leave persistent children.
- Windows CI builds and executes both policies.
