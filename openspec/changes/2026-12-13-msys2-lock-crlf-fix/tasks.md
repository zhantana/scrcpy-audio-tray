# Tasks

- [x] 1. Make package lock parsing normalize CRLF record endings while preserving strict equality.
- [x] 2. Add deterministic shell regression tests for LF/CRLF lock files and LF/CRLF `pacman -Q` output, match, mismatch, missing package, comments and blank lines.
- [x] 3. Wire the regression test into both scrcpy and Qt MINGW64 workflows before real package verification.
- [ ] 4. Obtain successful CI evidence for the regression suite and both real package-lock checks; then re-run scrcpy build/tests and native Windows smoke checks.
- [ ] 5. Update the MINGW64 toolchain validation task only after the required CI runs pass.
