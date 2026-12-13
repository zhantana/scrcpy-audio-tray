# Proposal: Native C++ v2 architecture

## Context

The repository currently contains a PowerShell v1 implementation and a C#/.NET 8 WPF v2 implementation on `v2-rewrite`. The C# version restores much of the v1 behavior, but its application orchestration remains concentrated in `App.xaml.cs`, and the media path still delegates to an external scrcpy process. The requested v2 goal is a comprehensive Windows desktop application with strong device management, low-latency audio, high-quality/high-refresh-rate mirroring, resilience, diagnostics, and a modern UI. v1 must remain available and independently installable.

## Decision to evaluate and adopt

Adopt a native-first Windows architecture:
- C++20 (upgrade to C++23 only where toolchain support is proven) for the host application, device/session orchestration, native media pipeline, Windows integration, and performance-critical code.
- Qt 6 (Qt Quick/QML for the modern UI; C++ for backend models and services) for the desktop shell.
- Keep the Android-side scrcpy server in Java initially because it relies on Android framework APIs such as MediaCodec and shell execution. Fork/pin and version it only when protocol or feature changes require it.
- Reuse and selectively refactor upstream scrcpy client components and its FFmpeg/SDL integration rather than rewriting codecs, packet handling, or Android capture from scratch.
- Keep an external official-scrcpy backend as a compatibility/fallback path during migration. The final native backend must be measured against it before becoming the default.
- Keep `legacy/v1/` untouched except for security fixes and packaging compatibility.

C# remains a viable alternative for a management-only application, and Rust remains viable for isolated safety-critical services. Neither is selected as the primary v2 implementation because the target is Windows-only, Qt provides a mature modern C++ desktop UI, and the existing media ecosystem and scrcpy host code are C/C++ oriented. A language change alone is not a performance optimization.

## Goals

1. Replace the C# v2 application architecture with a modular native C++ desktop application.
2. Define measurable performance baselines and optimize bottlenecks rather than promise an unverified 1000x gain.
3. Preserve all verified v1 capabilities and configuration data.
4. Support USB and Wi-Fi ADB, multiple devices, deterministic device selection, reconnect, and clean session lifecycle.
5. Deliver low-latency audio, high-quality video, adaptive codec/resolution/frame-rate configuration, and observability.
6. Make every behavior change specification-first through OpenSpec.
7. Provide automated tests, Windows CI, reproducible builds, signed/reproducible release artifacts where feasible, and an installer that coexists with v1.

## Non-goals

- Guaranteeing a 1000x end-to-end improvement where hardware, Android encoders, USB/Wi-Fi bandwidth, audio APIs, or display refresh are the limiting factors.
- Replacing Android's hardware codec implementation with a software codec by default.
- Maintaining wire compatibility with arbitrary scrcpy versions. Host and server protocol versions must be pinned and tested together.
- Removing v1 or silently migrating/removing user data.

## Migration strategy

Use a strangler migration: retain v1 and the existing C# v2 as reference implementations, introduce the native v2 on a dedicated branch, and migrate capability by capability. The external scrcpy backend remains available until native parity and performance gates pass. No default-branch replacement occurs before acceptance tests and a release candidate.

## Success criteria

- All v1 user-visible capabilities are mapped to OpenSpec requirements and have explicit parity status.
- Native v2 passes unit, integration, device-matrix, stress, and installer tests.
- Audio/video latency, jitter, dropped frames, CPU/GPU use, memory, reconnect time, and startup time are measured against the same devices and scenarios as the baseline.
- No regressions in device isolation, multi-instance handling, config migration, PIN handling, or process cleanup.
- v1 remains launchable and uninstallable independently.
