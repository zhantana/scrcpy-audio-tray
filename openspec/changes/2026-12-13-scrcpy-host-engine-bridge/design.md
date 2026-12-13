# Design: in-process scrcpy host engine bridge

## Source revision

- Upstream: https://github.com/Genymobile/scrcpy
- Tag: `v5.1`
- Commit: `3d624f8bab1295f3e8afc104296024128f62189a`
- Tag signature: verified by GitHub as valid.
- Source audit: `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-audio-pipeline.md`

## Proposed layering

```
Qt Quick UI
  ├─ Device / settings / diagnostics views
  └─ Video surface (Qt render thread)
          ▲ bounded frame queue (AVFrame ref ownership)
          │
C++ application services
  └─ ScrcpyEngineClient (RAII, async start/stop, typed events)
          ▲ versioned C ABI; no STL or Qt types across boundary
          │
scrcpy host engine (C11, pinned upstream modules)
  ├─ ADB tunnel + server lifecycle
  ├─ video/audio demuxers
  ├─ FFmpeg decoders + existing regulator
  ├─ pluggable video frame sink
  └─ audio output adapter (initially SDL-compatible)
          │
Android scrcpy server (Java, MediaCodec / AudioRecord)
```

## Refactor boundary

The current public `scrcpy(struct scrcpy_options *)` entry point is not a session API: it initializes SDL, creates an event loop, owns a screen window and calls process-global cleanup. The new engine must extract the lifecycle into an explicit session object with operations equivalent to:

- create(config, callbacks)
- start()
- request_stop(reason)
- join(timeout)
- destroy()

The CLI remains a thin adapter over the session API. The application API is versioned and size-tagged so future fields can be added without silently changing ABI layout.

No Qt object, QObject, QML engine, STL container, or C++ exception may cross the C ABI. Callback payloads use fixed-width scalar fields and opaque handles. Allocation and release must occur on the same side of the ABI unless an explicit engine-owned release function is called.

## Video frame handoff

- Reuse the upstream decoder and frame-source/frame-sink pipeline.
- Add an application-owned sink that retains an AVFrame reference and publishes it into a bounded queue.
- Queue capacity and overflow policy are configurable and measured; default policy favors freshness (drop stale queued frames) rather than blocking the decoder/UI.
- The first functional Qt presentation path uses software-decoded AVFrames, converts to a Qt-compatible RGBA image, and uploads through the Qt Quick render thread. This is a correctness-first path, not a claimed performance optimum.
- The upstream D3D11VA path is coupled to an SDL D3D11 renderer and produces NV12 texture-array surfaces. Qt 6.12's documented QSGD3D11Texture::fromNative() currently supports 2D RGBA textures only, so those NV12 frames cannot be wrapped directly.
- A later hardware path must add a GPU NV12-to-BGRA/RGBA conversion stage, then wrap the resulting 2D D3D11 texture on the Qt scene-graph render thread. Keep the SDL D3D11 path for the untouched upstream CLI baseline and rollback.
- Detailed source/API findings are recorded in `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-qt-rendering-interop.md`.
- Frame metadata includes PTS, dimensions, pixel format, color metadata and rotation/orientation information where available.

## Audio path

- Initial bridge keeps the upstream audio decoder, regulator and SDL output sink so the first integration does not simultaneously rewrite playback.
- Define a narrow audio-output interface and capture regulator/underrun metrics.
- WASAPI event-driven output is a separate candidate change after baseline traces. It must be compared with SDL using the same device, codec, buffer settings and loopback measurement.
- Do not call Qt audio APIs from the decoder thread.

## Threading and lifecycle

- Engine owns worker threads and joins them before destroying decoder, sink, queue or session state.
- Stop is idempotent and cancellation-aware.
- Callbacks are never invoked while holding internal locks.
- The Qt layer receives events through a thread-safe queue/Qt queued connection; no engine worker directly mutates UI state.
- One active session is supported initially. The API shape may carry a session ID, but concurrent sessions remain disabled until separately specified and tested.
- Engine teardown must not call `exit()`, `atexit(SDL_Quit)`, or process-global SDL shutdown that could affect Qt-owned resources.

## Build integration gate

The upstream client uses Meson/Ninja, C11, FFmpeg and SDL3; the planned desktop shell uses CMake/Qt. Do not assume the two build systems or CRTs are ABI-compatible. Prototype and compare:

1. a Meson-built engine DLL with a narrow C ABI and explicit allocator ownership;
2. a CMake-integrated upstream source build with pinned dependencies.

Select one only after clean Windows CI proves repeatability, dependency provenance, packaging and tests. Avoid passing CRT-owned allocations across a MinGW/MSVC boundary.

## Compatibility and rollback

- Keep the untouched official v5.1 executable/server as baseline.
- Keep the C ABI bridge behind an internal feature flag until the acceptance suite passes.
- On bridge failure, the application may launch the known-good official backend; fallback must be visible in diagnostics.
- Do not change server protocol in this change.
