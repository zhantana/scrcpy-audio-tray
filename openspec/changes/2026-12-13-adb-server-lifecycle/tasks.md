# Tasks

- [ ] 1. Add an explicit ProcessTreePolicy to AdbCommand, defaulting to TerminateTree.
- [ ] 2. Add persistentChildrenMayOutlive result metadata and document its meaning.
- [ ] 3. Update the Windows backend so TerminateTree assigns the Job Object before resume and PreservePersistentChildren skips Job Object assignment but still owns/terminates the direct client process.
- [ ] 4. Keep non-Windows behavior honest: no claim of process-tree containment.
- [ ] 5. Add a Windows regression test proving the preserve policy leaves a descendant alive and the test explicitly cleans it up.
- [ ] 6. Keep existing default-policy descendant timeout/cancellation tests passing.
- [ ] 7. Update ADB process OpenSpec requirements and record the official ADB server-launch rationale.
- [ ] 8. Run Windows CI and record source SHA, job, test output and artifact.
- [ ] 9. Add a later real-platform-tools integration gate for ADB server persistence and pipe EOF.
