# Tasks

- [x] 1. Create CMake/C++20/Qt 6 application target under `src/native-v2`; initial Windows MINGW64 build succeeded (CI run 49081588991).
- [x] 2. Add QML shell and truthful idle/disconnected states; offscreen QML smoke succeeded (CI run 49081588991).
- [x] 3. Implement transport-aware DeviceIdentity and unit tests; initial identity suite passed in CI run 49081588991.
- [x] 4. Implement and validate structured AdbRunner with bounded output, timeout and cancellation (Windows CI run 49082910592; see checkpoint below).
- [x] 5. Implement and validate Windows Job Object ownership and process-tree teardown, including containment failure handling (Windows CI run 49083593182).
- [x] 6. Add process helper and AdbRunner regression tests; the consolidated Qt Test executable passed in Windows CI run 49082910592.
- [x] 7. Add MINGW64 CI build/test/QML smoke workflow with package-lock enforcement.
- [x] 8. Verify this work interval did not modify protected legacy v1/C# v2 paths; compare evidence is recorded in the Windows Job Object launch change.
- [x] 9. Record CI evidence and update this task list after process-runner tests pass (run 49082910592).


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

## Successful process-runner CI checkpoint (2026-12-13)

- Windows GitHub Actions run: [49082910592](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49082910592), job `150981747784`, checked out source commit `c64c4eafc581f1ad43695fc07af72f2ecfca576a` on `v2-native-architecture`.
- The run completed successfully. The MINGW64 package lock and its LF/CRLF regression suite passed; CMake configure succeeded; all 49 Ninja build steps completed; `native-v2-tests.exe` linked; CTest reported `1/1` test passed; and the QML offscreen `--smoke-test` completed successfully.
- The consolidated Qt Test executable includes device identity assertions and AdbRunner cases for literal argument boundaries, bounded stdout/stderr retention while draining, runtime timeout, and cancellation.
- Build evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49082910592/artifacts/16663575238).
- This validates the current structured QProcess-based runner's exercised behavior on the Windows CI host. It does **not** validate race-free process-tree containment: `QProcess::start()` still occurs before `WindowsJob::attach()`, and there is no descendant-spawn test. Task 5 therefore remains open. The suspended `CreateProcessW` implementation is tracked separately in `2026-12-13-windows-job-object-launch`.
- This CI run is a build/test/smoke result, not a local Windows desktop, physical Android device, ADB hardware, WASAPI, or end-to-end audio acceptance test.

## Windows process-tree containment checkpoint (2026-12-13)

- The race-free Windows backend replaced the former post-start QProcess/Job Object attachment path. The process is created suspended, assigned to a kill-on-close Job Object, and resumed only after successful assignment.
- Windows CI run [49083593182](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49083593182), source commit `a0758489ea1813ad0d814131eb470b353935a0a4`, passed all 51 Ninja build steps, CTest (`1/1`, 1.12 seconds), and the QML offscreen smoke step.
- Windows-only test coverage now includes descendant termination on both timeout and cancellation, literal argument quoting (including empty, Unicode, quote and trailing-backslash cases), bounded stdout/stderr drain, and invalid-executable cleanup.
- Build evidence artifact: [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49083593182/artifacts/16663895071).
- No local Windows installation, real ADB server, physical Android device, WASAPI, or end-to-end latency test has been performed.
