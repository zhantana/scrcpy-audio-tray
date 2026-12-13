# Tasks

- [x] 1. Define AdbBinaryCandidate and AdbBinaryResolution value types.
- [x] 2. Implement deterministic candidate ordering: configured path, ANDROID_SDK_ROOT, ANDROID_HOME, LOCALAPPDATA SDK path, PATH.
- [x] 3. Normalize and deduplicate candidates without changing user environment.
- [x] 4. Probe candidates using AdbClient::probe and preserve source labels.
- [x] 5. Retain actionable diagnostics for rejected candidates and no-match results.
- [x] 6. Add unit tests for ordering, precedence, deduplication, fall-through and no-match.
- [x] 7. Keep ADB runtime unbundled and avoid automatic download/install.
- [x] 8. Run Windows CI and record exact source SHA, CTest output and artifact.

## Recovery checkpoint (2026-12-13 08:12 UTC)

- Implemented AdbBinaryCandidate and AdbBinaryResolution.
- Candidate order is configured path, ANDROID_SDK_ROOT/platform-tools, ANDROID_HOME/platform-tools, Windows LOCALAPPDATA/Android/Sdk/platform-tools, then PATH.
- Candidate paths are normalized and deduplicated; Windows comparison is case-insensitive.
- Each candidate is probed by AdbClient::probe. Only a validated candidate receives its source label and can be used to create the trusted AdbClient.
- Rejected candidates retain source/path/error diagnostics; no-match returns an actionable error.
- Added Qt tests for deterministic ordering, Windows case-insensitive deduplication, configured-path precedence, invalid-candidate fall-through and all-candidates-invalid behavior.
- The resolver is listed in both the application and test CMake targets. The test source contains the new resolver cases.
- Source commit: `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21`.
- At the time this initial checkpoint was written, Windows CI run [49085763829](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829) was still in progress. Its later successful result and exact evidence are recorded in the section below.
- No real Windows Platform Tools integration, ADB server persistence test, Android device discovery session, or UI wiring is claimed.


## Windows CI evidence (2026-12-13)

- Workflow run [49085763829](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829) completed successfully; job `150990712298` (`native-v2`) concluded `success`.
- The checkout log explicitly reports source SHA `3a972cd938c41b1dd1e5d4228ae5238b1d90eb21` on `v2-native-architecture`.
- Windows Server 2025 / MINGW64 Release configure and build succeeded. Ninja completed all 60 build steps, including `AdbBinaryResolver.cpp`, `AdbClient.cpp`, and `AdbRunnerTest.cpp`.
- Verbose CTest output: `native-v2-tests` passed; `100% tests passed, 0 tests failed out of 1`, total 2.34 seconds. The Qt offscreen QML `--smoke-test` also exited successfully.
- Artifact [native-v2-mingw64-evidence](https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49085763829/artifacts/16664460800), artifact ID `16664460800`, contains the package lock, package inventory, toolchain/Qt versions and CTest log.
- This is CI evidence only. Real Windows SDK/Platform Tools discovery, real ADB server behavior, physical Android discovery and UI integration remain unverified.
