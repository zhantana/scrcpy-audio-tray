# Proposal: repeatable end-to-end audio latency benchmark

## Why

The audio path has several independent buffers and clock domains. Source review found a documented 50 ms target audio buffer and 10 ms output buffer, but these settings do not equal total end-to-end latency. No performance improvement can be claimed from configuration values or logs alone.

A repeatable measurement must compare the same signal as heard from the phone and from the PC output, while preserving the untouched scrcpy v5.1 baseline.

## Scope

Create a small benchmark procedure and analysis tool that:
- generates a deterministic audio probe WAV with repeated identifiable pulses/chirps;
- records the phone's local playback and the forwarded PC playback simultaneously through one microphone/recording clock;
- detects both signal arrivals using cross-correlation;
- reports per-event delay, median, p95, p99, jitter and detection confidence;
- stores the raw recording and machine/device/configuration metadata;
- supports comparing official scrcpy v5.1 settings with later candidate engines.

Use Android 13+ playback duplication where available so the phone continues playing locally while audio is forwarded. Where duplication is unavailable, the procedure must report that acoustic two-path comparison cannot be performed with this method.

## Non-goals

- Do not estimate end-to-end latency from log timestamps alone.
- Do not infer performance from the configured `--audio-buffer` or `--audio-output-buffer` values.
- Do not change the scrcpy audio pipeline as part of this benchmark change.
- Do not promise a universal latency target before baseline data is collected.

## Acceptance criteria

- The probe signal is deterministic and versioned.
- The analysis tool detects two distinct arrivals and rejects low-confidence recordings.
- It reports delay distribution and confidence rather than a single unqualified number.
- Results include source revision, device, Android build, Windows build, audio endpoint, transport, codec, buffer settings and recording sample rate.
- The procedure can be repeated for USB and Wi-Fi and compared across runs.
