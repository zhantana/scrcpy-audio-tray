# Qt 6 UCRT64 prototype CI result

Date: 2026-12-13  
Workflow run: 49078320747  
Conclusion: success.

## Verified

- Windows x64 GitHub Actions runner.
- MSYS2 UCRT64 environment.
- Qt Base: 6.12.1-2.
- Qt Declarative: 6.12.1-1.
- Qt ShaderTools: 6.12.1-1.
- Qt reported version: 6.12.1.
- GCC: 16.2.0.
- CMake: 4.5.1.
- Ninja: 1.13.2.
- CMake configure succeeded.
- C++20 Qt Quick project compiled.
- QML ApplicationWindow loaded under the offscreen/software Qt Quick backend and exited successfully.

## Conclusion

The candidate unified MSYS2 UCRT64 toolchain can build both the pinned scrcpy v5.1 host source (separate Meson build) and a C++20/Qt Quick/CMake prototype on Windows.

This proves toolchain feasibility only. It does not yet prove the production engine DLL/session bridge, release packaging, graphics performance, LGPL compliance, or physical-device behavior.

## Remaining gates

- Complete the scrcpy release executable runtime smoke test.
- Compare deployment/update ergonomics with an MSVC Qt distribution.
- Complete Qt and transitive dependency license notices/relinking strategy.
- Build the actual native application skeleton only after recording the toolchain decision in the parent OpenSpec design.
