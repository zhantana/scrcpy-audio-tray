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

## 2. Architectural implications

1. The current scrcpy audio path already contains clock-drift compensation, buffering control, and underrun handling. Replacing it wholesale without comparative measurements risks regressions.
2. Audio latency is distributed across Android capture buffering, MediaCodec input/output scheduling, socket transport, host demux/decode, regulator target buffering, SDL device buffering, and the Windows audio endpoint. A single `--audio-buffer` value is not the complete end-to-end latency.
3. Android capture timestamp quality is a first-class variable. The host regulator relies on packet PTS to estimate timing and correct drift.
4. The Android server and host protocol are coupled. Any packet/header/PTS behavior change must be versioned and tested as a host/server pair.
5. SDL3 is the current playback abstraction in this upstream revision. A WASAPI-native output backend should be treated as an experiment behind an interface and compared against SDL, not assumed to be faster.
6. The Android server remains Java/MediaCodec/AudioRecord based. There is no evidence from this source review alone that rewriting it in C++/NDK would improve latency or reliability.

## 3. Initial measurement plan (not yet executed)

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

## 4. Candidate investigation areas (not approved patches)

- Add opt-in diagnostic counters/timestamps around existing capture, packet send/receive, decode, regulator and playback stages.
- Evaluate a WASAPI output implementation behind a host audio-output interface, retaining SDL as fallback.
- Evaluate queue bounds and regulator policy only after baseline traces identify a measurable bottleneck.
- Keep protocol changes out of the first instrumentation patch unless strictly required.

Each candidate must have its own OpenSpec proposal/design/tasks, compatibility tests, rollback plan, and measured acceptance criteria before source modification.

## 5. Scope and limitations

Reviewed source files include the Android audio capture/encoder classes and host demuxer/audio regulator/player listed above. This audit does not yet constitute a complete review of all socket setup, server `Streamer` implementation, FFmpeg build configuration, SDL build configuration, Windows-specific packaging, or the full video pipeline.

The source was read through GitHub at the immutable v5.1 tag. No source files were modified. No Windows build, Android server build, real-device test, or performance test was run.
