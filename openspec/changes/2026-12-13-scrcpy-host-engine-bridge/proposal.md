# Proposal: in-process scrcpy host engine bridge

## Why

The native v2 desktop application is planned around Qt 6 / Qt Quick and a C++ application layer. The pinned scrcpy v5.1 host client is a C11 program whose public `scrcpy()` entry point currently owns SDL initialization, an SDL event loop, a screen window, and global cleanup behavior. Calling that entry point directly from a Qt application would preserve a separate SDL-centric application lifecycle rather than provide a clean embeddable media engine.

The source also already exposes a useful internal pipeline: demuxers feed FFmpeg decoders, and decoded frames are delivered through frame-source/frame-sink interfaces. That provides a practical extraction point for an in-process engine without rewriting the protocol or codecs.

## Scope

Create a controlled host-engine integration layer based on the pinned Genymobile/scrcpy v5.1 source:

- extract session lifecycle from the CLI entry point into an explicit, reusable engine/session API;
- expose a versioned C ABI that the C++/Qt application can call;
- preserve upstream ADB tunnel, server launch, demux, decode, timestamp and regulator logic where practical;
- provide a bounded video-frame handoff to a Qt-owned renderer without calling Qt/QML APIs from decoder threads;
- keep SDL audio output as the initial known-good output path while defining an audio-output abstraction for later WASAPI evaluation;
- preserve the official unmodified scrcpy client as baseline and fallback.

The first implementation must remain single-active-session. The API should not promise concurrent multi-device media sessions.

## Non-goals

- Do not rewrite the Android server in C++/NDK.
- Do not change the host/server wire protocol for the initial bridge.
- Do not replace FFmpeg decoding or the existing audio regulator before measurement.
- Do not claim lower latency until measured against the untouched v5.1 baseline.
- Do not remove or alter v1 PowerShell or the existing C# v2 compatibility path.

## Acceptance criteria

- The native application can start, stop, join and destroy one scrcpy-backed session in-process without launching `scrcpy.exe`.
- The engine API has explicit ownership, thread-safety, cancellation and error semantics.
- Video frames cross into the Qt renderer through a bounded queue with explicit frame lifetime; decoder threads never block on the UI thread.
- SDL lifecycle is no longer process-global in a way that can terminate the Qt application (in particular, no engine-owned `atexit(SDL_Quit)`).
- Audio remains functional using the upstream-compatible initial output path.
- Host and Android server remain pinned to the same protocol revision.
- Tests cover repeated start/stop, disconnect, startup failure, device loss and teardown races.
- No regression or performance claim is accepted without Windows and physical-device evidence.

## Decision gates

- Select the build toolchain only after a reproducible Windows CI prototype compares the upstream Meson build with the intended Qt/CMake toolchain.
- Evaluate WASAPI as a separate later change after baseline audio traces exist.
- Any protocol or Android server change requires its own OpenSpec change.
