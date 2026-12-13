# CI evidence review: MINGW64 baseline and package lock

Date: 2026-12-13

## Scope

This review inspects the GitHub Actions job summaries, individual step summaries, and decoded job logs for the recorded CI runs. It distinguishes the historical baseline evidence from later workflow source changes.

## Verified run evidence

### scrcpy v5.1 MINGW64 baseline

- Workflow run: https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49079551636
- Job: `Build upstream v5.1 (Windows x64 / MINGW64)`
- Job conclusion: success.
- Verified steps include pinned submodule checkout, upstream revision check, official Android server download/hash verification, libusb package archive hash verification and install, debug configure/build/test, release configure/build, native Windows runtime check, `scrcpy.exe --version`, `scrcpy.exe --help`, and artifact upload.
- The job summary reports 13 upstream tests passed.
- Evidence artifact: `scrcpy-v5.1-mingw64-baseline`, artifact ID `16661242719`.

### Qt 6 MINGW64 smoke

- Workflow run: https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49078975723
- Job: `qt6-mingw64`
- Job conclusion: success.
- Verified steps include MINGW64 Qt setup, toolchain capture, CMake configure, C++ build, offscreen QML load and evidence artifact upload.
- Evidence artifact: `qt6-mingw64-toolchain-evidence`, artifact ID `16661432741`.

### Audio latency analysis tools

- Workflow run: https://github.com/zhantana/scrcpy-audio-tray/actions/runs/49077737236
- Job: `python-tests`
- Job conclusion: success.
- Synthetic benchmark test step completed successfully; the existing benchmark OpenSpec records 4 passing tests.

## Important evidence limitation: package lock check

The current checked-in workflow source `.github/workflows/scrcpy-v5.1-mingw64-baseline.yml` contains a call to:

`bash tools/ci/verify_msys2_lock.sh ci/msys2/mingw64-scrcpy-packages.lock`

The current native-v2 workflow similarly checks `mingw64-qt-packages.lock`.

However, the decoded logs for historical scrcpy run `49079551636` show the package inventory capture step but do not show invocation of `verify_msys2_lock.sh` or its verification output. Therefore this run cannot be cited as proof that the lock-check step executed. The run may predate the workflow edit that introduced that check.

Consequently:
- The package lock files and checker are present in the repository.
- The current workflow definitions invoke the checker.
- Execution of the checker is **not yet verified by the historical run reviewed here**.
- OpenSpec task 8 remains unchecked until a run triggered from a commit containing the current workflow completes and its log proves the lock check passed.
- Do not mark exact package pin enforcement complete solely because the checker script exists.

## Follow-up

1. Trigger the scrcpy MINGW64 workflow from the current branch after the lock-check workflow revision is present.
2. Confirm logs contain one `OK: package version` line per lock entry and the final `MSYS2 critical package lock verified.` message.
3. Trigger the native-v2 MINGW64 workflow and verify the Qt lock similarly.
4. Archive both run IDs and the package-lock output in this audit directory.
5. Only then mark the relevant OpenSpec task complete.

## Non-claims

This review does not prove physical Android-device compatibility, audio latency, WASAPI playback, Qt rendering performance, complete native-v2 feature parity, or release packaging compliance.
