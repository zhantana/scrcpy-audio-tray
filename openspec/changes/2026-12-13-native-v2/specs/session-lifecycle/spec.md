# Device session lifecycle specification

## Requirement: Explicit session state machine

Each forwarding session MUST have an explicit state machine with typed transitions, cancellation and a monotonically increasing generation identifier.

### Scenario: Start and stop
- GIVEN a selected device is ready
- WHEN the user starts forwarding
- THEN the session MUST transition through validated startup states to Running
- AND each failure MUST identify the failed stage and release resources already acquired.

### Scenario: Stop during startup
- GIVEN a session is connecting or initializing media
- WHEN the user stops or cancels it
- THEN all pending work MUST be cancelled
- AND late callbacks from the cancelled generation MUST be ignored.

### Scenario: Rapid restart
- GIVEN the user rapidly starts and stops forwarding
- WHEN overlapping lifecycle requests arrive
- THEN operations MUST be serialized or explicitly superseded
- AND no orphan process, socket, device-side service or stale audio buffer may survive the completed stop.

## Requirement: Owned process supervision

The application MUST track the exact process instances it starts. It MUST NOT infer ownership or media state from a global count of processes sharing an executable name.

### Scenario: Unrelated scrcpy process
- GIVEN the user independently starts or stops another scrcpy instance
- WHEN the application monitors its own session
- THEN the unrelated process MUST NOT trigger a restart or stop of the application's session.

### Scenario: Owned process exits
- GIVEN the application-owned backend process exits unexpectedly
- WHEN the exit is observed
- THEN exactly one session failure/recovery transition MUST occur
- AND the process handle and associated resources MUST be released.

## Requirement: Safe keep-awake journal

Any temporary device setting changed by the application MUST be recorded against the exact device identity and operation that changed it.

### Scenario: Device disconnects during keep-awake
- GIVEN the application changes a device screen timeout
- WHEN the device disconnects before restoration
- THEN the pending restoration record MUST remain associated with that device
- AND MUST NOT be applied to a different selected device.

### Scenario: Restore only owned changes
- GIVEN the user changes the same device setting while a session is active
- WHEN the application stops
- THEN it MUST restore the original value only if the current value still matches the value applied by the application
- AND MUST otherwise preserve the user's newer value.

## Requirement: UI-independent session services

The application/session core MUST NOT depend on Qt widgets, QML, WPF or a UI dispatcher.

### Scenario: UI thread is busy
- GIVEN the UI thread is busy rendering or handling input
- WHEN ADB or media operations continue
- THEN session progress and teardown MUST remain independent of the UI thread
- AND UI updates MUST be delivered through a thread-safe event boundary.
