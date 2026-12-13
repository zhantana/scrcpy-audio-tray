# Tasks

- [x] 1. Add MINGW64 scrcpy debug/release build and runtime workflow.
- [x] 2. Verify upstream scrcpy tests and native Windows version/help execution (13/13 tests; CI run 49079551636).
- [x] 3. Add MINGW64 Qt Quick C++20/CMake smoke workflow and verify QML load (CI run 49078975723).
- [x] 4. Capture Qt-side package versions (Qt 6.12.1, GCC 16.2.0, CMake 4.5.1, Ninja 1.13.2).
- [x] 5. Capture scrcpy dependency versions, PE imports and runtime dependency evidence (see audit/scrcpy-baseline-result.md).
- [x] 6. Compare MINGW64 with UCRT64 results; MINGW64 selected, UCRT64 rejected for the observed loader failure.
- [x] 7. Record final unified toolchain choice in native-v2 design.
- [x] 8. Add and enforce MSYS2 package-version locks; validate CRLF-safe parsing, strict mismatch/missing-package failures and both real package-lock gates. See [MSYS2 lock CI evidence](../2026-12-13-msys2-lock-crlf-fix/audit/ci-validation.md).
- [ ] 9. Complete third-party license, notice and release-packaging review.
