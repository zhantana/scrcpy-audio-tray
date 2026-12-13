# Tasks

- [x] 1. Record the selected official upstream repository, release tag and immutable commit SHA (Genymobile/scrcpy v5.1; resolved commit `3d624f8bab1295f3e8afc104296024128f62189a`; annotated tag signature verified by GitHub).
- [x] 2. Inspect the upstream source tree, host/server module boundaries, build requirements and upstream license file (source/build map recorded in `audit/scrcpy-v5.1-audio-pipeline.md`; third-party dependency redistribution review remains task 9).
- [x] 3. Select a pinned official Git submodule at `third_party/scrcpy` with a manifest-backed local patch series; rationale and patch policy are recorded in `design.md`.
- [ ] 4. Define the initial patch set as individual OpenSpec changes with measurable acceptance criteria.
- [x] 5. Build the untouched upstream baseline and capture its version/hash (MINGW64 debug/release build, 13/13 tests, native `--version`/`--help`; CI run 49079551636; executable and server hashes recorded in `audit/scrcpy-baseline-result.md`).
- [ ] 6. Build the controlled fork reproducibly on a clean Windows environment.
- [ ] 7. Verify host/server protocol compatibility and Android device matrix.
- [ ] 8. Run audio/video quality, latency, reconnect, lifecycle and resource regression tests against upstream baseline.
- [ ] 9. Complete third-party license and distribution review.
- [ ] 10. Document rebase, security update, rollback and fallback procedures.
