# Tasks

- [x] 1. Create CMake/C++20/Qt 6 application target under `src/native-v2`; initial Windows MINGW64 build succeeded (CI run 49081588991).
- [x] 2. Add QML shell and truthful idle/disconnected states; offscreen QML smoke succeeded (CI run 49081588991).
- [x] 3. Implement transport-aware DeviceIdentity and unit tests; initial identity suite passed in CI run 49081588991.
- [ ] 4. Implement and validate structured AdbRunner with bounded output, timeout and cancellation.
- [ ] 5. Implement and validate Windows Job Object ownership and process-tree teardown, including containment failure handling.
- [ ] 6. Add process helper and AdbRunner regression tests; current implementation is awaiting CI validation.
- [x] 7. Add MINGW64 CI build/test/QML smoke workflow with package-lock enforcement.
- [ ] 8. Verify legacy v1/v2 files remain unchanged against the baseline audit.
- [ ] 9. Record CI evidence and update this task list after process-runner tests pass.
