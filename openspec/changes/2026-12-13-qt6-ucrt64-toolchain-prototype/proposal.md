# Proposal: validate Qt 6 Quick on the scrcpy UCRT64 toolchain

## Why

The untouched scrcpy v5.1 Windows client now compiles under MSYS2 UCRT64 with GCC, Meson and Ninja. The planned desktop shell uses C++20, CMake and Qt Quick. Before selecting the production Windows toolchain, verify that Qt Quick can be built and loaded under the same UCRT64 environment. A unified toolchain may avoid crossing MSVC/MinGW CRT boundaries between the Qt shell and the scrcpy C engine.

## Scope

- Add a minimal, isolated Qt 6.11+ / C++20 / CMake smoke project under experiments.
- Build it with the MSYS2 UCRT64 compiler and CMake/Ninja.
- Load a QML ApplicationWindow under the offscreen/software Qt Quick backend.
- Run this as a Windows GitHub Actions job and capture Qt/compiler/CMake versions.

## Non-goals

- This is not the production application skeleton.
- Do not move or replace the existing C# v2 or v1 implementation.
- Do not decide the final toolchain solely from a successful compile; packaging, Qt licensing, D3D11 interop and user development workflow remain part of the decision.
- Do not add Qt dependencies to the scrcpy submodule.

## Acceptance criteria

- A clean Windows runner installs Qt Quick and builds the smoke project with C++20.
- The QML module loads in offscreen mode and exits successfully.
- The CI report captures Qt, GCC, CMake and Ninja versions.
- The experiment remains isolated and can be deleted without affecting production sources.
