# Design: repeatable end-to-end audio latency benchmark

## Measurement principle

Play the same deterministic probe from the Android device while keeping its local output audible and forwarding the captured output to Windows. Record both the phone speaker and PC output in the same microphone recording. Since both arrivals are captured on one recorder clock, the time difference between their matched probe waveforms estimates end-to-end forwarding latency without synchronizing Android and Windows system clocks.

The preferred method is scrcpy playback duplication (`--audio-dup`, Android 13+). Apps may opt out of playback capture; the procedure must verify that both paths are present before accepting a measurement.

## Probe signal

- The implemented generator emits a deterministic 48 kHz mono WAV with six independently seeded segments, each containing eight logarithmic chirps (80 ms) separated by 500 ms gaps; segments are separated by one second.
- The manifest records each segment's exact sample offset/length, chirp frequencies, seed and WAV SHA-256.
- The analyzer resamples reference and recording to 16 kHz, applies a 250-7200 Hz band-pass, and uses normalized FFT cross-correlation for each segment.
- Each segment must produce two confident arrivals within the configured 20-1000 ms window; the earlier arrival is treated as phone-local playback and the later as forwarded PC playback.
- Six per-recording delay estimates are emitted; the aggregator combines repeated recordings before reporting more stable p95/p99 values.
- The probe is windowed and peak-limited to avoid clipping.

## Recording

- Record through one microphone/audio interface and one capture clock.
- Position phone and PC speaker outputs so both are clearly represented; avoid automatic gain control/noise suppression where possible.
- Use a quiet room and keep speaker/microphone geometry fixed between baseline and candidate runs.
- Record at 48 kHz or higher, with uncompressed WAV/FLAC.
- Capture at least 30 seconds after a warm-up period; repeat each condition at least five times.

## Analysis

- Load the reference probe and recorded waveform.
- Apply band-limited preprocessing and normalized cross-correlation.
- Identify the direct phone arrival and forwarded PC arrival for each probe event.
- Reject events when peak confidence or separation is insufficient.
- Compute per-event delay, median, p95, p99, standard deviation and robust jitter (p95-p50).
- Preserve raw per-event detections and analysis parameters in JSON/CSV.

The tool must not silently choose ambiguous peaks. If speaker geometry or reflections make two arrivals indistinguishable, mark the recording invalid and request a better recording.

## Test matrix

- Transports: USB and Wi-Fi.
- Modes: audio-only and audio+video.
- Codecs: Opus baseline; AAC/FLAC/raw only when supported and relevant.
- Audio options: default target/output buffers, then controlled one-variable-at-a-time sweeps.
- Runs: at least five repeats per condition.
- Device and host metadata: exact device model, Android build/API, Windows build, CPU/GPU, audio endpoint, sample rate, codec, scrcpy commit and CLI options.

## Synthetic validation

A synthetic regression fixture includes a phone-local signal, a delayed PC signal at a known 130 ms offset, an additional reflection, and background noise. The regression suite verifies recovery within 1 ms, deterministic probe generation, and repeated-run aggregation. GitHub Actions run 49077737236 completed successfully: 4 tests passed in 0.72 seconds.

## Interpretation

- Compare candidate and baseline under identical physical setup and settings.
- Report distributions and raw recordings; do not present one best run as representative.
- Treat audio glitch rate/underruns as a separate quality dimension from latency.
- A latency reduction is accepted only if it does not materially worsen underruns, dropouts or audio continuity.
