# Tasks

- [x] 1. Record the explicit pairing/connect flow and secret-handling contract in OpenSpec.
- [ ] 2. Add typed async operation request/result/state and a worker-thread coordinator.
- [ ] 3. Implement explicit pair operation using validated endpoint and ephemeral six-digit code; redact all result/log paths.
- [ ] 4. Expose pairing form state and operation status through AppController; clear the QML secret field immediately on submit.
- [ ] 5. After pair success, refresh discovery only; do not auto-connect.
- [ ] 6. Add explicit Connect action to current advertised _adb-tls-connect._tcp service rows; connect only the selected endpoint.
- [ ] 7. Refresh discovery after successful connect and distinguish paired from connected state.
- [ ] 8. Add fake-ADB tests for validation, secret redaction, operation cancellation, duplicate requests, pair/connect command separation and refresh behavior.
- [ ] 9. Run Windows MINGW64 Release CI and record exact source SHA, CTest, QML smoke and artifact.
- [ ] 10. Verify v1 and C# v2 protected trees remain untouched.
- [ ] 11. Leave real phone pairing/connect validation open until performed on the user's Windows host.

## Security constraints

- Pairing code is ephemeral and must not be persisted or logged.
- No automatic connection after pairing.
- No connection to mDNS endpoints other than an explicit user selection from the current successful discovery snapshot.
- No session start or stream forwarding.

## Implementation progress (not yet validated)

- Task 1 is complete: proposal, design and security limitations are documented.
- Typed operation result/request structures, a worker-thread coordinator and AppController API declarations/dispatch have been added, but task 2 remains open until both CMake targets compile and lifecycle/cancellation tests pass.
- Pairing/connect behavior, QML, automated tests and Windows CI remain incomplete.
- No task is considered CI-verified at this checkpoint.
