# Proposal: native v2 application foundation

## Why

The Windows toolchain is now validated: MSYS2 MINGW64 builds the pinned scrcpy v5.1 host and the Qt 6.12.1 Quick prototype. The repository still lacks the actual native application. This change creates the first production C++/Qt foundation while preserving the legacy PowerShell v1 and C# v2 applications unchanged.

## Scope

1. Add a C++20 / Qt 6.12 / CMake native application skeleton under `src/native-v2`.
2. Add a QML desktop shell with truthful disconnected/idle states and no fabricated live device or latency values.
3. Add a transport-aware device identity model. Never merge devices by model name.
4. Add a structured ADB process runner with argument arrays (no shell string concatenation), bounded stdout/stderr, timeout, cancellation and Windows Job Object process-tree cleanup.
5. Add Qt Test coverage for identity matching and process execution behavior.
6. Add a MINGW64 Windows CI workflow that enforces the Qt package lock, builds the app, runs tests and loads QML offscreen.

## Non-goals

- Do not delete, rename or modify the legacy v1/v2 implementations.
- Do not yet implement device polling, Wi-Fi pairing, audio/video sessions, screen control, PIN storage, tray integration or installer packaging.
- Do not modify scrcpy source in this change; engine integration is tracked by the separate host-engine-bridge OpenSpec change.
- Do not claim a live phone connection or latency measurement from placeholder UI.

## Acceptance criteria

- The native app builds with the selected MINGW64/Qt toolchain.
- QML loads in CI offscreen.
- Device identity tests prove two devices with the same model but different serials are not merged.
- ADB commands are passed as executable + argument list; shell metacharacters remain literal arguments.
- Timeout/cancellation terminates the owned process and its descendants when the Job Object can be assigned.
- Output is drained but bounded; truncation is reported.
- All tests pass on Windows CI.
