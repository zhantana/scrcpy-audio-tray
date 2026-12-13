# Proposal: Asynchronous ADB discovery

## Why

The native v2 shell currently reports a truthful disconnected state, but it does not resolve an ADB executable or discover attached devices. The ADB runner, client, parser and binary resolver are implemented and covered by Windows CI, yet there is no application-level orchestration boundary. Calling those blocking APIs from AppController would freeze the Qt GUI thread.

## Scope

- Add an application-owned asynchronous discovery coordinator between AppController and the ADB core.
- Resolve and validate ADB off the GUI thread, then query `devices -l` and mDNS services.
- Publish typed discovery snapshots and actionable diagnostics to the UI.
- Support explicit refresh, cancellation, stale-result rejection and deterministic shutdown.
- Keep the UI disconnected/empty until a validated discovery result arrives.
- Keep ADB unbundled; do not download or install platform-tools.

## Non-goals

- No automatic Wi-Fi pairing or connection.
- No device session/media startup.
- No periodic polling, reconnect policy or device selection persistence.
- No claim of real-device validation from fake-ADB CI tests.

## Acceptance

- GUI thread never executes ADB subprocess work.
- Refresh is asynchronous and duplicate requests are coalesced or superseded deterministically.
- Cancellation and shutdown terminate owned transient ADB work without leaving child processes.
- Results from an obsolete generation cannot overwrite a newer snapshot.
- UI exposes only devices returned by the validated ADB client, with transport identity preserved.
- Unit tests cover resolver failure, empty devices, multiple same-model devices, mDNS parsing, cancellation and stale generations.
- Windows CI build, CTest and QML smoke pass.
