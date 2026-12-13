# Tasks

- [x] 1. Add the pinned scrcpy v5.1 source as a traceable submodule and record the patch policy (`third_party/scrcpy`; patch manifest at `third_party/patches/scrcpy/manifest.yml`).
- [ ] 2. Refactor the upstream CLI lifecycle into an explicit session object without changing behavior.
- [ ] 3. Define and implement the versioned C ABI (create/start/stop/join/destroy/events).
- [ ] 4. Add lifecycle tests for startup failure, disconnect, repeated stop and teardown races.
- [ ] 5. Add the bounded AVFrame sink and explicit reference/ownership rules.
- [ ] 6. Add the Qt-side frame consumer and safe render-thread handoff.
- [ ] 7. Preserve SDL audio output as the first bridge backend and verify audio continuity.
- [ ] 8. Prototype clean Windows builds for Meson DLL vs CMake integration; record toolchain and CRT decision.
- [ ] 9. Add Windows CI build and test jobs for the engine bridge.
- [ ] 10. Run physical-device compatibility tests and compare against untouched scrcpy v5.1.
- [ ] 11. Keep the bridge opt-in until all required acceptance criteria pass.
- [ ] 12. Evaluate WASAPI output only in a separate OpenSpec change after baseline measurements.
