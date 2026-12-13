# Tasks

- [x] 1. Make package lock parsing normalize CRLF record endings while preserving strict equality.
- [x] 2. Add deterministic shell regression tests for LF/CRLF lock files and LF/CRLF `pacman -Q` output, match, mismatch, missing package, comments and blank lines.
- [x] 3. Wire the regression test into both scrcpy and Qt MINGW64 workflows before real package verification.
- [x] 4. Obtain successful CI evidence for the regression suite and both real package-lock checks; re-run scrcpy build/tests and native Windows smoke checks. See [audit/ci-validation.md](audit/ci-validation.md).
- [x] 5. Update the MINGW64 toolchain validation task after the required CI runs passed.
