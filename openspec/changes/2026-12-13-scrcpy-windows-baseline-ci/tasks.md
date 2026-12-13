# Tasks

- [x] 1. Add the Windows UCRT64 baseline workflow on the development branch only.
- [x] 2. Configure checkout of the scrcpy submodule at its pinned commit.
- [x] 3. Add the official v5.1 server download step with SHA-256 verification.
- [x] 4. Configure MSYS2 UCRT64 dependencies and capture compiler/package versions.
- [x] 5. Add the Meson/Ninja build step for untouched v5.1 with D3D11VA enabled.
- [x] 6. Add upstream Meson test and executable smoke-check steps.
- [x] 7. Configure upload of build and test evidence as an Actions artifact.
- [x] 8. Review CI runs and record UCRT64 feasibility: compilation and 13 tests pass, but native executable load fails with 0xC0000139; see `audit/first-ci-attempt.md`. MINGW64 replacement baseline passes in the separate `2026-12-13-mingw64-toolchain-validation` change.
- [ ] 9. Complete the enforced MINGW64 package lock/check in `2026-12-13-mingw64-toolchain-validation` before production CI.
