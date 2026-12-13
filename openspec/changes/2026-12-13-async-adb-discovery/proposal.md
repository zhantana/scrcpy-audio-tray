# Proposal: asynchronous ADB discovery in Native v2

## Problem

Native v2 now has a validated ADB binary resolver, a typed ADB client, pure parsers for `adb devices -l` and `adb mdns services`, and tested Windows process-tree handling. The application still reports a permanent disconnected placeholder because these pieces are not connected to an application-level asynchronous discovery flow.

Calling the resolver or ADB client synchronously from the Qt GUI thread would freeze the interface and violate the AdbRunner contract.

## Proposed change

Add an application-owned asynchronous discovery controller that:
- resolves and validates the ADB executable off the GUI thread;
- starts or attaches to the shared ADB server using the trusted AdbClient;
- collects `devices -l` and mDNS service snapshots;
- parses results with the existing pure parser;
- exposes explicit discovery states, diagnostics and device rows to QML;
- supports manual refresh without allowing overlapping jobs;
- shuts down safely and ignores stale worker results.

The initial implementation is read-only discovery. It does not add pairing/connect controls or start audio/video sessions.

## Scope

- Add a typed discovery snapshot and asynchronous controller.
- Integrate the controller with AppController and QML.
- Add deterministic fake-ADB tests for success, no-device, invalid-binary, command failure, refresh coalescing and stale-result handling where feasible.
- Keep the UI truthful: discovered, unauthorized, offline and no-device states must remain distinct.
- Record exact Windows CI evidence in this change.

## Non-goals

- Real-device acceptance (separate manual gate).
- Pairing/connect user workflows.
- Multi-device session support.
- Audio/video streaming, WASAPI, tray lifecycle or installer work.
- Automatic ADB download or installation.

## Acceptance criteria

- No ADB resolution or command execution occurs on the GUI thread.
- Startup discovery and explicit refresh are asynchronous.
- The UI presents the actual device records and actionable errors, never fabricated connected status.
- ADB shared-server descendants are not accidentally killed by the client process wrapper.
- Repeated refresh requests do not create concurrent ADB discovery jobs.
- CI build, tests and QML smoke pass; real Platform Tools/device verification remains clearly outstanding.
