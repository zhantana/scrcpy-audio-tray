# Tasks

- [ ] 1. Define AdbBinaryCandidate and AdbBinaryResolution value types.
- [ ] 2. Implement deterministic candidate ordering: configured path, ANDROID_SDK_ROOT, ANDROID_HOME, LOCALAPPDATA SDK path, PATH.
- [ ] 3. Normalize and deduplicate candidates without changing user environment.
- [ ] 4. Probe candidates using AdbClient::probe and preserve source labels.
- [ ] 5. Retain actionable diagnostics for rejected candidates and no-match results.
- [ ] 6. Add unit tests for ordering, precedence, deduplication, fall-through and no-match.
- [ ] 7. Keep ADB runtime unbundled and avoid automatic download/install.
- [ ] 8. Run Windows CI and record exact source SHA, CTest output and artifact.
