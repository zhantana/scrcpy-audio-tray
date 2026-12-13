# Design: typed ADB client and discovery

## Components

- AdbBinaryInfo: absolute executable path, parsed version, provenance/source and validation status.
- AdbClient: owns the trusted binary path and AdbRunner; constructs structured arguments and sets PreservePersistentChildren for adb.exe invocations.
- AdbDeviceParser: pure parser for devices -l and mdns services output; no process or UI dependency.
- AdbDeviceRecord: DeviceIdentity plus ADB state, source, product/device metadata and observation timestamp.
- Pair/connect validators: parse host:port and pairing code before process creation.

## Command construction

- ADB binary path must be absolute and validated as a regular executable.
- Run adb --version before discovery and retain the raw version output for diagnostics.
- Every AdbClient command uses ProcessTreePolicy::PreservePersistentChildren because any first ADB client invocation may start the detached shared server.
- The process policy must not be exposed as a free-form UI option or accepted from an arbitrary executable path.
- devices -l and mdns services are read-only discovery commands.
- connect and pair use separately validated arguments.
- Device-scoped commands must insert -s <exact-serial> or a supported transport selector before the operation; never rely on implicit first-device selection.

## devices -l parsing

Parse each non-header line into:
- serial token;
- state token (device, offline, unauthorized, recovery, sideload, no permissions, etc.);
- key:value metadata tokens such as model, product, device, transport_id, usb and connection type.

Keep raw serial exactly as returned. Model/product/device are display metadata only. A missing transport ID is allowed. Malformed lines produce diagnostics and are skipped rather than partially fabricating an identity.

## mDNS parsing

Parse service instance, service type and endpoint as separate fields. Preserve the exact service instance for identity; normalize only for comparisons. Do not merge an mDNS record with an ADB serial record unless an explicit endpoint/service correlation is available.

## Validation

- Pairing code: exactly six ASCII digits after trimming.
- Endpoint: host plus numeric TCP port 1–65535. Support IPv4, DNS hostnames and bracketed IPv6; reject unbracketed IPv6 ambiguity, whitespace, control characters and shell metacharacters.
- Serial: non-empty, bounded length, no whitespace/control characters; pass as one argument.
- All user input remains an individual argv element.

## Async boundary

AdbRunner is blocking and must execute off the Qt GUI thread. This change provides the typed synchronous client core and pure parser; an asynchronous discovery coordinator and UI binding follow separately.

## Verification

- Unit tests use fixed stdout fixtures and fake helper invocations.
- Windows CI validates process policy selection, argument boundaries, parser behavior and QML shell build.
- A later manual integration gate uses the exact pinned Windows platform-tools adb.exe to verify --version, devices -l, mdns services, server persistence, and stdout/stderr EOF.

## Persistent-policy trust boundary

On Windows, AdbClient accepts only an absolute existing file named adb.exe. The version probe itself uses the default TerminateTree policy, because a candidate executable is not yet validated and must not be allowed to leave persistent children. Only after the ADB version output is recognized and the path is accepted does the AdbClient issue operational commands with PreservePersistentChildren. The policy is not exposed as a QML/UI setting.
