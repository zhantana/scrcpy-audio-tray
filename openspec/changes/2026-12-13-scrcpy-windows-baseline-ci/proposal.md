# Proposal: Windows CI baseline for upstream scrcpy v5.1

## Why

The native engine bridge cannot be designed responsibly until the untouched upstream host client can be built and tested on a Windows runner. The upstream v5.1 build uses Meson/Ninja, C11, FFmpeg, SDL3 and optional D3D11VA; the planned desktop shell uses Qt/CMake. The toolchain boundary is currently an explicit decision gate.

## Scope

Add an opt-in GitHub Actions workflow on the active development branch that:
- checks out this repository and the pinned scrcpy submodule;
- obtains the official v5.1 Android server artifact and verifies its documented SHA-256;
- configures and builds the untouched scrcpy host client with the Windows MSYS2 UCRT64 toolchain;
- runs the upstream Meson test suite and basic executable smoke checks;
- records compiler, Meson, Ninja and package versions as CI artifacts.

This is an initial toolchain feasibility/smoke workflow, not yet a bit-for-bit reproducible dependency build.

## Non-goals

- Do not modify upstream scrcpy source.
- Do not publish or replace the official release binaries.
- Do not treat a successful build as a physical-device or performance test.
- Do not decide the final Qt/CMake versus Meson engine integration from this one workflow.

## Acceptance criteria

- CI builds the pinned v5.1 host client on Windows x64.
- The official server artifact hash is checked before use.
- Upstream tests and `scrcpy --version` / `scrcpy --help` checks execute.
- Toolchain and package versions are retained for review.
- Failures remain visible; no job silently skips tests.
