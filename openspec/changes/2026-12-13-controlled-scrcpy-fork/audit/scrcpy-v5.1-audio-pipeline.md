# scrcpy 5.1 audio pipeline source audit

Audit date: 2026-12-13  
Repository: https://github.com/Genymobile/scrcpy  
Release tag: `v5.1`  
Annotated tag object: `a5c0d5b19dcd97d3494e184f17620c22486ea014`  
Resolved commit: `3d624f8bab1295f3e8afc104296024128f62189a`  
Tag signature: GitHub reports `verified=true` (`reason=valid`).  
License file: repository root `LICENSE`, Apache License 2.0.

This is a source-level audit of the pinned upstream source. It is not a build, runtime, device, latency, or performance test.

## 1. Verified source map

### Android server — capture and encoding

- `server/src/main/java/com/genymobile/scrcpy/audio/AudioDirectCapture.java`
  - Uses Android `AudioRecord` for direct capture.
  - Configures the recorder using `AudioConfig`.
  - Contains Android-version-specific compatibility handling, including Android 11 foreground workaround and a Vivo fallback path.
- `server/src/main/java/com/genymobile/scrcpy/audio/AudioPlaybackCapture.java`
  - Implements playback capture through Android audio policy APIs, including reflective access to hidden audio-policy classes.
  - Capture compatibility is platform-dependent; this path must be tested across Android versions and vendors.
- `server/src/main/java/com/genymobile/scrcpy/audio/AudioRecordReader.java`
  - Reads audio from `AudioRecord`.
  - Uses `AudioRecord.getTimestamp(..., TIMEBASE_MONOTONIC)` when available.
  - Falls back to estimated timestamps and enforces monotonically increasing PTS.
- `server/src/main/java/com/genymobile/scrcpy/audio/AudioEncoder.java`
  - Uses Android `MediaCodec`.
  - Separates input and output work using bounded task queues (capacity 64); the source comment notes that actual outstanding MediaCodec buffers normally limit work to around four.
  - Sends an audio stream header and encoded packets through the server `Streamer`.
- `server/src/main/java/com/genymobile/scrcpy/audio/AudioRawRecorder.java`
  - Supports raw PCM stream path.
  - Sends a disable-stream message when capture is unavailable before stream startup.
  - Uses a dedicated recording thread and reports fatal termination to its listener.

### Android server — packet framing and session lifecycle

- `server/src/main/java/com/genymobile/scrcpy/device/Streamer.java`
  - Writes a 4-byte codec identifier when stream metadata is enabled.
  - Writes 12-byte frame metadata containing PTS/flags and payload length when frame metadata is enabled.
  - Writes packet payload after the metadata and has codec-specific configuration-packet handling for Opus and FLAC.
- `server/src/main/java/com/genymobile/scrcpy/Server.java`
  - Opens a `DesktopConnection`, creates audio capture and streamer objects, and starts the appropriate asynchronous audio processor.
  - Audio capture is an independent media processor; host behavior deliberately permits video mirroring to continue if audio alone fails unless `--require-audio` is enabled.

### Host — demux, decode, regulate, playback

- `app/src/demuxer.c`
  - Defines a 12-byte media packet header.
  - Receives codec ID, PTS/flags, packet length and packet payload.
  - Maps audio codec IDs including Opus, AAC, FLAC and raw PCM to FFmpeg codec IDs.
  - The parser rejects invalid packet sizes; packet maximum is defined in source.
- `app/src/audio_regulator.c` and `app/src/audio_regulator.h`
  - Maintain a producer/consumer audio buffer.
  - Initial playback waits until target buffering is reached.
  - Underflow inserts silence rather than dropping late-arriving samples.
  - Uses FFmpeg libswresample compensation to regulate drift and recover toward target buffering.
  - Detects PTS discontinuities (source comment identifies a threshold above 100 ms) and resets compensation state.
- `app/src/audio_player.c`
  - Uses SDL3 audio stream/device APIs for output.
  - Configures output sample format as float32 little-endian.
  - Uses separate target buffering delay and output buffer duration settings.
  - SDL callback pulls samples from the regulator and feeds the output stream.

## 2. Documented defaults and protocol observations

The pinned v5.1 `doc/audio.md` documents:
- audio forwarding is supported on Android 11+; Android 10 and earlier disable capture;
- default audio codec is Opus, with AAC, FLAC and raw PCM alternatives;
- default target audio buffering is 50 ms;
- default audio output buffering is 10 ms;
- `--audio-buffer` changes the target buffering, which may not be reached during frequent underruns;
- `--audio-output-buffer` controls a distinct output-side buffer and should not be changed without evidence.

The server `Streamer` source confirms the packet framing expected by the host demuxer: a 4-byte codec identifier (when enabled), then repeated 12-byte frame metadata plus payload. The PTS and packet flags share the 64-bit metadata field. Host and Android server must therefore be treated as one protocol-compatible version pair.

The v5.1 annotated tag notes a send timeout on video and audio sockets, in addition to fixes for startup connection failures and audio capture cleanup. These changes reinforce that transport backpressure and teardown behavior are part of the audio reliability path, not merely codec concerns.

## 3. Architectural implications

1. The current scrcpy audio path already contains clock-drift compensation, buffering control, and underrun handling. Replacing it wholesale without comparative measurements risks regressions.
2. Audio latency is distributed across Android capture buffering, MediaCodec input/output scheduling, socket transport, host demux/decode, regulator target buffering, SDL device buffering, and the Windows audio endpoint. A single `--audio-buffer` value is not the complete end-to-end latency.
3. Android capture timestamp quality is a first-class variable. The host regulator relies on packet PTS to estimate timing and correct drift.
4. The Android server and host protocol are coupled. Any packet/header/PTS behavior change must be versioned and tested as a host/server pair.
5. SDL3 is the current playback abstraction in this upstream revision. A WASAPI-native output backend should be treated as an experiment behind an interface and compared against SDL, not assumed to be faster.
6. The Android server remains Java/MediaCodec/AudioRecord based. There is no evidence from this source review alone that rewriting it in C++/NDK would improve latency or reliability.

## 4. Initial measurement plan (not yet executed)

For an untouched v5.1 baseline and every later candidate, collect:

- acoustic or electrical loopback end-to-end latency (median, p95, p99);
- startup-to-first-audible-sample latency;
- audio buffer occupancy over time and regulator target;
- underrun count and inserted-silence duration;
- PTS discontinuities and timestamp fallback frequency;
- packet arrival interval/jitter and socket send/receive failures;
- CPU, memory, and thread activity;
- audio continuity during USB/Wi-Fi transition, reconnect, device lock/unlock, and rapid stop/start.

Use a repeatable signal (for example, a deterministic click/pulse sequence) and an external or loopback capture path. Record device model, Android build, Windows build, audio endpoint, transport, sample rate, codec, scrcpy options, and test duration. Do not infer acoustic latency from log timestamps alone.

No benchmark values are claimed in this report.

## 5. Candidate investigation areas (not approved patches)

- Add opt-in diagnostic counters/timestamps around existing capture, packet send/receive, decode, regulator and playback stages.
- Evaluate a WASAPI output implementation behind a host audio-output interface, retaining SDL as fallback.
- Evaluate queue bounds and regulator policy only after baseline traces identify a measurable bottleneck.
- Keep protocol changes out of the first instrumentation patch unless strictly required.

Each candidate must have its own OpenSpec proposal/design/tasks, compatibility tests, rollback plan, and measured acceptance criteria before source modification.

## 6. Host embedding boundary observations

- `app/src/scrcpy.h` exposes only `scrcpy(struct scrcpy_options *)` and an exit-code enum; it does not expose a create/start/stop/join session object or a public media-frame callback API.
- `app/src/scrcpy.c` initializes SDL events, installs `atexit(SDL_Quit)`, creates an SDL event loop, and in non-debug builds stores the main scrcpy state in a static singleton. This is suitable for the upstream CLI lifecycle but is not a safe reusable Qt engine API.
- The decoder pipeline already supports custom frame sinks through `sc_frame_source_add_sink()`. Video frames are currently delivered to `s->screen.frame_sink`; audio frames are delivered to `s->audio_player.frame_sink`. This provides a clear seam for an application-owned frame sink and audio-output adapter.
- The video decoder and audio decoder run on worker threads. Any Qt integration must use explicit AVFrame reference ownership and a bounded handoff queue; it must not invoke Qt/QML rendering APIs directly from decoder threads.
- Audio demuxer initialization currently sets `set_recv_date=false`, so the audio decoder path does not request receive-date propagation in the same way as buffered video. Packet PTS and an independent capture/loopback measurement are therefore important for audio timing diagnostics.

These observations are the basis for the separate `2026-12-13-scrcpy-host-engine-bridge` OpenSpec change.

## 7. Build-system and test-suite observations

- The host client is built as C11 using Meson/Ninja (`meson.build`, `app/meson.build`). It depends on FFmpeg libraries (`libavformat`, `libavcodec`, `libavutil`, `libswresample`) and SDL3; Windows builds additionally include the D3D11VA interop path when enabled.
- The Android server is a separate Gradle Android application module (`server/build.gradle`) invoked by the root Meson build through `server/meson.build` and `server/scripts/build-wrapper.sh`. The v5.1 server module uses Android Gradle Plugin 9.5.3, compile SDK 37, min SDK 21, and versionName 5.1.
- The documented Windows developer build path is MSYS2/MinGW with Meson, GCC, pkg-config, SDL3, FFmpeg and libusb. The documented release process cross-compiles Windows binaries from Linux. The project also supports a prebuilt Android server artifact; the documented v5.1 server SHA-256 is `7adb82c9634e015df3b34d7eef44a2a0fde4cd2a5d302a886e438e47f15c1739`.
- Upstream includes a native C test suite under `app/tests`, including `test_audiobuf.c`; this source review does not establish that the tests pass in our environment.
- The official upstream `LICENSE` is Apache-2.0. A complete redistribution inventory still needs to account for bundled or dynamically linked FFmpeg, SDL3, dav1d, libusb, ADB/platform-tools, Android Gradle dependencies, and packaging choices. This remains open under task 9.

These findings mean the scrcpy host engine is not currently a CMake-native library. Integrating it into the planned Qt/CMake application will require an explicit build boundary decision: either maintain a separately built Meson host component with a stable IPC/API boundary, or maintain a carefully controlled CMake integration of upstream C sources and their dependency graph. Do not assume either option is already validated.

## 8. Scope and limitations

Reviewed source files include the Android audio capture/encoder classes and host demuxer/audio regulator/player listed above. This audit does not yet constitute a complete review of socket creation/tunnel setup, every dependency's redistribution terms, Windows-specific packaging, or the full video pipeline.

The source was read through GitHub at the immutable v5.1 tag. No source files were modified. No Windows build, Android server build, real-device test, or performance test was run.
