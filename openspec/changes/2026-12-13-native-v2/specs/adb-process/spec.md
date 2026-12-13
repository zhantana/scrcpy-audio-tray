# ADB process execution specification

## Requirement: Structured process arguments

The application MUST invoke ADB using structured argument boundaries. It MUST NOT build a single command string by concatenating serials, addresses, pairing codes or UI-provided values.

### Scenario: Device serial contains special characters
- GIVEN an ADB serial or endpoint is received from discovery
- WHEN a device-scoped command is constructed
- THEN the serial MUST be passed as one validated argument
- AND MUST NOT be interpreted as additional command-line options.

### Scenario: User enters a Wi-Fi address or pairing code
- GIVEN a user enters an address or pairing code
- WHEN connect or pair is invoked
- THEN each value MUST pass a domain-specific validator
- AND invalid input MUST be rejected before process creation.

## Requirement: Typed Android shell commands

The application MUST NOT expose arbitrary shell command fragments to ordinary UI or domain callers. Required shell operations MUST be represented by typed commands with validated arguments.

### Scenario: Unlock gesture
- WHEN the application sends a swipe or key event
- THEN coordinates and key codes MUST be validated numeric values
- AND the generated command MUST not permit shell metacharacters from user input.

### Scenario: Device setting update
- WHEN the application changes a device setting
- THEN the setting name and value MUST come from an allowlisted operation
- AND the target device MUST be explicit.

## Requirement: Bounded and cancellable ADB execution

Every ADB operation MUST have a deadline, cancellation support, deterministic process cleanup and bounded output capture.

### Scenario: Operation timeout
- GIVEN an ADB command exceeds its configured deadline
- WHEN the deadline expires
- THEN the process and any owned child process MUST be terminated
- AND the caller MUST receive a typed timeout result with captured diagnostic output.

### Scenario: User cancellation
- GIVEN a long-running connect, pair or discovery operation
- WHEN the user cancels it
- THEN cancellation MUST propagate to the process
- AND no later callback may mutate a session that has already moved to a newer generation.

### Scenario: Output volume
- GIVEN ADB emits unusually large stdout or stderr
- WHEN output is captured
- THEN memory use MUST remain bounded
- AND truncation MUST be indicated in diagnostics.

## Requirement: ADB binary provenance

The application MUST use a known, versioned ADB binary from the selected dependency set.

### Scenario: Version mismatch
- WHEN the detected ADB binary does not match the pinned compatible dependency
- THEN diagnostics MUST show the actual and expected versions
- AND the application MUST either use the bundled compatible binary or fail with an actionable message.


## Requirement: preserve the shared Windows ADB server

The Windows ADB client MAY launch a detached, long-lived ADB server as a child process. The process runner MUST NOT terminate this shared server when an individual ADB client invocation exits. The exception MUST be explicit and restricted to the trusted, version-pinned adb executable; ordinary helper and media processes MUST retain process-tree containment.

### Scenario: First ADB command starts the server

- GIVEN the ADB server is not running
- WHEN a trusted ADB client command starts the server as a detached child
- THEN the invocation MUST use the explicit persistent-child policy
- AND the ADB server MUST remain available after the client invocation exits
- AND the result MUST indicate that persistent children may outlive the invocation.

### Scenario: Ordinary owned process times out

- GIVEN an ordinary helper or media process uses the default process-tree policy
- WHEN the command times out or is cancelled
- THEN the root process and all contained descendants MUST be terminated.

### Scenario: ADB client output pipes

- GIVEN the ADB server is launched from a client whose stdout/stderr are captured
- WHEN the client exits
- THEN the server MUST NOT retain the client invocation's output pipe handles
- AND the runner MUST observe EOF and finish draining both streams.
