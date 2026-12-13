# Native v2 (C++ / Qt)

This directory is the new native Windows application. It is additive and does not replace:
- `legacy/v1` (PowerShell/WinForms);
- `src/PhoneAudioTray` (existing C# v2).

## Selected toolchain

- MSYS2 MINGW64
- GCC 16.2.0
- Qt 6.12.1
- CMake 4.5.1
- Ninja 1.13.2

## Build

Open an MSYS2 MINGW64 shell at the repository root:

```bash
cmake -S src/native-v2 -B build/native-v2 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-v2
ctest --test-dir build/native-v2 --output-on-failure
```

The initial UI is intentionally idle. Device discovery and media sessions are not implemented yet.
