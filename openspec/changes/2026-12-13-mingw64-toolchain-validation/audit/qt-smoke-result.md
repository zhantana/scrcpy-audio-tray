# MINGW64 Qt Quick prototype result

Date: 2026-12-13  
Workflow run: 49078975723  
Conclusion: success.

## Verified

- Windows x64 runner and MSYS2 MINGW64.
- Qt Base: 6.12.1-2.
- Qt Declarative: 6.12.1-1.
- Qt ShaderTools: 6.12.1-1.
- Qt reported version: 6.12.1.
- GCC: 16.2.0.
- CMake: 4.5.1.
- Ninja: 1.13.2.
- CMake configure succeeded.
- C++20 Qt Quick project compiled.
- QML ApplicationWindow loaded with the offscreen/software backend and exited successfully.

The MINGW64 prototype therefore passes the same Qt Quick smoke criteria as the UCRT64 prototype, with the same Qt and compiler versions. MINGW64 remains the leading unified candidate because it also matches scrcpy's documented Windows build environment and uses the MSVCRT runtime rather than the UCRT import set implicated in the UCRT64 scrcpy launch failure.

This does not yet prove the scrcpy runtime or final app packaging.
