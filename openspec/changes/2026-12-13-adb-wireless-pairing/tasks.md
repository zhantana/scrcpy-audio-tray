# Tasks

- [x] 1. Record the explicit pairing/connect flow and secret-handling contract in OpenSpec.
- [x] 2. Add typed async operation request/result/state and a worker-thread coordinator.
- [x] 3. Implement explicit pair operation using validated endpoint and ephemeral six-digit code; redact all result/log paths.
- [x] 4. Expose pairing form state and operation status through AppController; clear the QML secret field immediately on submit.
- [x] 5. After pair success, refresh discovery only; do not auto-connect.
- [x] 6. Add explicit Connect action to current advertised _adb-tls-connect._tcp service rows; connect only the selected endpoint.
- [x] 7. Refresh discovery after successful connect and distinguish paired from connected state.
- [x] 8. Add fake-ADB tests for validation, secret redaction, operation cancellation, duplicate requests, pair/connect command separation and refresh behavior.
- [x] 9. Run Windows MINGW64 Release CI and record exact source SHA, CTest, QML smoke and artifact.
- [x] 10. Verify v1 and C# v2 protected trees remain untouched for this implementation interval.
- [ ] 11. Verify real phone pairing/connect on the user's Windows host using [the manual real-device acceptance checklist](audit/manual-real-device-acceptance.md).

## Security constraints

- Pairing code is ephemeral and must not be persisted or logged.
- No automatic connection after pairing.
- No connection to mDNS endpoints other than an explicit user selection from the current successful discovery snapshot.
- No session start or stream forwarding.

## Implementation and CI status

- Tasks 1–8 are implemented and covered by the Windows MINGW64 test run below. The tests include coordinator cancellation/duplicate rejection, pairing validation and result redaction, and the current successful mDNS connect-service gate.
- Task 9 passed on source SHA `366096347d7fb2112c290178ea75142496b232ed`: Release configure, all 68 Ninja build steps, direct QtTest exit 0, CTest 1/1 passed (5.25 seconds), QML offscreen smoke passed, and evidence artifact uploaded (ID `16666897150`).
- Task 10 was checked by comparing `612c97fdd10b212589db83c25241593b767fa6ba...366096347d7fb2112c290178ea75142496b232ed`. The changed paths in this interval are the Native v2 workflow, OpenSpec audit/checkpoints, and `src/native-v2/**`; no `legacy/**` or `src/PhoneAudioTray/**` files changed.
- Task 11 is intentionally open: CI uses fake ADB and does not establish behavior with real Android hardware, the Android wireless debugging pairing UI, local firewall/network, or the user's installed platform-tools.
- Pairing-code handling is best-effort transient clearing only. ADB CLI process arguments may be observable to privileged local process-inspection tools while the command runs; no secure-memory-erasure claim is made.
- This feature ends at ADB pairing/connect and discovery refresh. It does not add disconnect, scrcpy session start, or audio/video forwarding.


## Manual acceptance plan

The complete real-device test procedure, prerequisites, positive/negative test cases, pass/fail criteria, result table and secret-handling checks are maintained in [audit/manual-real-device-acceptance.md](audit/manual-real-device-acceptance.md). Task 11 remains open until the user executes the procedure on their Windows PC and Android phone and confirms the observed results. Do not record pairing codes, private IP addresses, serial numbers or unredacted screenshots in the repository.
