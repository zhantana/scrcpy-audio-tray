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


## Process-runner CI checkpoint (2026-12-13)

- CI run `49082403482` checked out commit `f8c08e4139e29aec6f3b117de635a49683a82b08`; CMake configure and toolchain lock verification succeeded.
- The build stopped while compiling `ProcessTestHelper.cpp`: `QCoreApplication: No such file or directory`. The helper target used Qt Core APIs but did not link `Qt6::Core`, so CMake did not propagate the Qt include directories.
- Corrected `src/native-v2/tests/CMakeLists.txt` by linking `native-v2-process-helper` privately to `Qt6::Core` (commit `f4bdc11d5e52246d87c36ad47fddeafca96f89cf`).
- This is a build-system dependency correction, not evidence that AdbRunner tests pass. Tasks 4–6 and 9 remain open until a CI run containing this fix builds and executes the tests successfully.


## Single-entry-point CI checkpoint (2026-12-13)

- CI run `49082625954` checked out `f4bdc11d5e52246d87c36ad47fddeafca96f89cf`. Toolchain lock verification and CMake configure succeeded; the Qt Core linkage correction allowed the process helper, application, and test translation units to compile.
- Linking `native-v2-tests.exe` then failed because both `DeviceIdentityTest.cpp` and `AdbRunnerTest.cpp` supplied `QTEST_GUILESS_MAIN`, producing duplicate `main` definitions. The test suite did not execute.
- Merged the device identity test slots into the single `AdbRunnerTest.cpp` runner, removed the second test source from the CMake executable and deleted the now-redundant source file. The suite retains the identity and process-runner assertions while having one executable entry point.
- Updated the design to require one Qt Test main per executable. The fix is not validated until a subsequent CI run builds and executes the tests; tasks 4–6 and 9 remain open.
