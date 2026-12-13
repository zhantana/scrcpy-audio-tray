# Proposal: structured ADB client and device discovery

## Context

The native v2 shell currently reports an honest disconnected state, but it has no device discovery. The structured ADB runner now supports explicit process-tree ownership and a narrowly scoped persistent-child policy for the detached Windows ADB server.

The next step is a typed ADB client and deterministic parsing layer. Device identity and discovery requirements already exist in the native-v2 OpenSpec.

## Goals

1. Resolve and validate a trusted ADB executable and record its version.
2. Construct every ADB invocation from a QStringList; never concatenate a shell command.
3. Use PreservePersistentChildren only for the trusted adb.exe client because any client command may bootstrap the shared ADB server.
4. Parse adb devices -l and adb mdns services into records that preserve serial, transport ID, model metadata, mDNS service instance, endpoint, state and source.
5. Validate connect/pair input before process creation.
6. Keep ambiguous device records separate; never merge by model name.
7. Add fixture-based tests independent of a physical phone.

## Non-goals

- Arbitrary Android shell command strings.
- Automatic pairing without user-supplied pairing code.
- Session start or media transport in this change.
- Claiming real ADB server compatibility until the pinned Windows platform-tools integration gate passes.

## Acceptance

- Parser fixtures cover USB, TCP, offline, unauthorized, multiple same-model devices, transport IDs and mDNS records.
- Invalid host/port and pairing-code inputs are rejected before ADB process creation.
- All device-scoped commands require an explicit serial or transport target.
- The trusted ADB client selects PreservePersistentChildren; generic commands retain TerminateTree.
- Windows CI builds and runs the parser/command tests.
