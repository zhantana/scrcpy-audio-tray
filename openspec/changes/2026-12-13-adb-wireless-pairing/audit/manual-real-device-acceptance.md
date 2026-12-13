# Manual real-device acceptance — wireless ADB pairing and connect

## 1. Purpose and acceptance boundary

This checklist defines the manual acceptance required before marking task 11 in this OpenSpec change complete. It validates the native v2 application against a real Windows host, the user's installed Android Platform Tools, an Android phone, and the actual local network.

This is not covered by the fake-ADB unit tests or the Windows CI run. Passing this checklist establishes only ADB wireless pairing, mDNS service discovery, explicit wireless connect, and discovery refresh/recovery. It does not establish scrcpy session startup, audio capture, video streaming, audio latency, or long-term reconnect behavior.

## 2. Safety and test setup

- [ ] Use a trusted private Wi-Fi network. The Windows PC and Android phone should be connected to the same LAN; guest Wi-Fi, client isolation, VPN routing, or multicast filtering can prevent mDNS discovery.
- [ ] Keep Android Developer options and Wireless debugging enabled only for the duration of testing.
- [ ] Do not publish screenshots containing pairing codes, private IP addresses, device serials, account details, or other network identifiers.
- [ ] Do not paste the six-digit pairing code into issue trackers, chat, terminal transcripts, logs, or this document.
- [ ] Do not treat a successful Pair operation as proof of a connected transport. Pair and Connect are separate user actions.
- [ ] Close or account for other ADB clients that may modify the shared ADB server state during the test.
- [ ] Record non-secret environment details in the results section: Windows version, phone manufacturer/model (optional), Android version, application build/commit, Android Platform Tools version, and network type (home/private LAN; no SSID or public IP).

## 3. Preconditions

- [ ] Build and launch the native v2 application from the intended Windows environment.
- [ ] Confirm the application resolves an ADB executable. If resolution fails, record the displayed diagnostic and stop; do not substitute an unverified executable.
- [ ] Confirm the resolved executable is the expected Android Platform Tools `adb` installation and record `adb version` output without including personal paths if they reveal private information.
- [ ] On the phone, open Developer options → Wireless debugging and enable it.
- [ ] Confirm the phone and PC are on the same trusted network.
- [ ] Run Refresh once and observe the device and wireless-service sections before pairing.

## 4. Test cases

### A. ADB binary resolution and initial discovery

- [ ] ADB resolution succeeds using the intended configured path, Android SDK location, or PATH candidate.
- [ ] The application starts discovery without freezing the UI.
- [ ] Discovery completion or failure is communicated distinctly; an empty successful result is not confused with a query failure.
- [ ] If the phone is already connected over USB, its device row is shown with a meaningful transport/state. This is an optional baseline and must not be confused with wireless pairing.
- [ ] Refresh can be cancelled where the UI offers cancellation; after cancellation the UI remains responsive and a later refresh can run.

Expected result: the application can execute real ADB discovery and display its result without blocking the UI. Record whether USB discovery was available; USB is not a prerequisite for wireless pairing.

### B. Pairing input validation

- [ ] Submit with an empty endpoint; the application rejects it before starting an ADB operation.
- [ ] Submit with an invalid/malformed endpoint; the application rejects it.
- [ ] Submit with a code shorter or longer than six ASCII digits, or containing non-digits; the application rejects it.
- [ ] Confirm invalid submissions do not start a background ADB operation and do not expose the entered code in status text.

Expected result: invalid input is rejected locally and no pairing command is launched.

### C. Successful wireless pairing

- [ ] On the phone's Wireless debugging page, choose the action to pair a device using a pairing code.
- [ ] Enter the phone's displayed pairing IP address and pairing port in the app's pairing endpoint field. This is the pairing endpoint, not the later connect-service endpoint.
- [ ] Enter the six-digit pairing code into the password-masked field.
- [ ] Click Pair once.
- [ ] Confirm the code field clears immediately after submission.
- [ ] Confirm the UI indicates an operation is active and remains responsive.
- [ ] Confirm a successful pairing result is eventually reported.
- [ ] Confirm discovery refreshes after pairing.
- [ ] Confirm pairing alone does not automatically issue a wireless Connect operation or claim that the device is connected.

Expected result: the ADB pairing operation succeeds, the UI clears the secret field, and discovery refreshes. Pairing and transport connection remain distinct states.

### D. mDNS connect-service discovery

- [ ] After successful pairing, inspect the wireless debugging services list.
- [ ] Look for a service whose type is exactly `_adb-tls-connect._tcp.`.
- [ ] Confirm the service row displays an endpoint and an explicit Connect action.
- [ ] Do not confuse the pairing endpoint/port with the mDNS connect-service endpoint/port.
- [ ] If no connect service appears, refresh once and wait for discovery to finish.
- [ ] If it remains absent, record the mDNS status and network conditions; do not manually invent an endpoint or bypass the advertised-service selection gate.

Expected result: a currently advertised connect service can be selected. A missing service is recorded as a discovery/network failure, not silently treated as a successful connection.

### E. Explicit wireless connect

- [ ] Click Connect only on the currently advertised `_adb-tls-connect._tcp.` service row.
- [ ] Confirm the operation runs asynchronously and the UI remains responsive.
- [ ] Confirm the operation reports success or a sanitized failure.
- [ ] After success, confirm discovery refreshes.
- [ ] Confirm the device appears in the ADB device list with state `device` and a wireless/network transport indication, where exposed by the current UI.
- [ ] Confirm the UI does not report a connected state merely because pairing succeeded.

Expected result: explicit Connect succeeds against the selected current mDNS endpoint, and the refreshed device list confirms the connected transport.

### F. Negative and stale-state behavior

Perform these only when they can be done safely without disrupting unrelated ADB work.

- [ ] With Wireless debugging disabled on the phone, refresh discovery and confirm stale services are not presented as current successful discovery results.
- [ ] If the app has an old service row after a failed mDNS refresh, confirm it cannot be used to bypass the current-successful-snapshot requirement.
- [ ] Attempt a second Pair or Connect while one wireless operation is active; confirm duplicate concurrent submission is rejected or otherwise handled according to the designed single-operation policy.
- [ ] Cancel an in-progress operation when practical; confirm the UI returns to a usable state and a subsequent operation can be started.
- [ ] Enter an incorrect pairing code once, if safe; confirm failure is reported without revealing the code in status or logs. Do not repeatedly guess codes.
- [ ] Restore Wireless debugging and refresh; confirm discovery can recover.
- [ ] If the phone changes networks or its advertised endpoint changes, confirm the app requires a fresh discovery snapshot and a new explicit selection.

Expected result: failures and stale service records do not result in an unintended connection, secret disclosure, stuck UI, or permanently unusable coordinator.

### G. Secret-handling inspection

- [ ] The pairing code is masked while being entered.
- [ ] The field clears immediately after Pair submission, including when the operation later fails.
- [ ] The application status and visible diagnostics do not display the pairing code.
- [ ] The code is not written to application settings or OpenSpec records.
- [ ] Do not claim secure-memory zeroization: the CLI receives the code as a process argument, and privileged local process-inspection tools may observe it while ADB is running.

Expected result: the application avoids persistence and application-level disclosure, while the documented process-argument exposure remains understood and accepted for this development-stage workflow.

## 5. Overall pass/fail criteria

The real-device task may be marked passed only when all mandatory checks below succeed:

1. The application resolves and runs the intended real ADB executable.
2. A real Android Wireless debugging pairing operation succeeds.
3. The pairing code field clears immediately and is absent from visible application status/diagnostics.
4. A current `_adb-tls-connect._tcp.` service is discovered from a successful mDNS query.
5. The user explicitly selects Connect and the real ADB wireless transport becomes visible as `device` after refresh.
6. Pairing does not auto-connect.
7. At least one recovery check confirms the application can refresh and operate again after a failed/cancelled or temporarily unavailable operation.
8. No unrelated legacy v1 or C# v2 behavior is modified as part of this acceptance.

If the network prevents mDNS discovery, record the result as BLOCKED/ENVIRONMENT rather than marking the feature passed. If pairing or connect fails with a reproducible application defect, record FAIL with sanitized diagnostics and keep task 11 open.

## 6. Result record

Fill this section after testing. Never enter the pairing code or other secrets.

| Field | Result |
|---|---|
| Test date/time and timezone | Pending |
| Application commit/build | Pending |
| Windows version | Pending |
| Android version | Pending |
| Android Platform Tools / ADB version | Pending |
| Network conditions (private LAN, same subnet, VPN/client isolation) | Pending |
| ADB resolution | NOT RUN |
| Initial discovery | NOT RUN |
| Input validation | NOT RUN |
| Real pairing | NOT RUN |
| Pairing field cleared | NOT RUN |
| mDNS connect service discovered | NOT RUN |
| Explicit wireless connect | NOT RUN |
| Device state after refresh | NOT RUN |
| Failure/cancel/recovery | NOT RUN |
| Secret visibility inspection | NOT RUN |
| Overall result | NOT RUN |

### Sanitized observations

- ADB resolution/discovery:
- Pairing result (success/failure only; no code):
- mDNS result:
- Connect result:
- Device state/transport:
- Recovery result:
- Sanitized error text:
- Screenshots/evidence location (redacted; do not commit private screenshots by default):

### Acceptance decision

- [ ] PASS — all mandatory criteria met on a real device.
- [ ] FAIL — a reproducible product defect remains; task 11 stays open.
- [ ] BLOCKED — environment/network/device prerequisite prevented a valid test; task 11 stays open.

Tester confirmation:
- Date:
- Notes:

## 7. Known scope limits

Passing this checklist does not validate disconnect, scrcpy process/session startup, Android audio capture, host audio playback, video decode/render, audio/video synchronization, end-to-end latency, or performance. Those require separate OpenSpec changes and their own test plans.
