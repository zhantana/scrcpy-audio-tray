# Session recovery checkpoint

Date: 2026-12-13

## Purpose

Record a durable recovery point after a conversation interruption. This file is a status snapshot only; it does not approve a new architecture or source patch.

## Repository state verified

- Repository: `zhantana/scrcpy-audio-tray`
- Working branch: `v2-native-architecture`
- Protected branches remain out of scope: `main`, `v1-stable`, and `v2-rewrite`.
- A GitHub compare against the previously recorded checkpoint commit `ca9ea4915eda9b85e86ebc13872303677cb26b6f` reports `v2-native-architecture` as 128 commits ahead and 0 behind.
- The compare reports additional committed work beyond that earlier checkpoint, including native-v2 scaffolding, Qt smoke workflows, pinned scrcpy source integration, audio-latency tooling, CI workflows, and several OpenSpec changes.
- This API comparison did not expose the current branch-head SHA in its compact result. Do not infer or fabricate it; retrieve it explicitly before any operation requiring an expected-head lease.

## Existing durable artifacts verified on the branch

### Native v2 and architecture

- `openspec/changes/2026-12-13-native-v2/proposal.md`
- `openspec/changes/2026-12-13-native-v2/design.md`
- `openspec/changes/2026-12-13-native-v2/tasks.md`
- `openspec/changes/2026-12-13-native-v2/audit/phase-0-initial-audit.md`
- `openspec/changes/2026-12-13-native-v2/audit/phase-0-follow-up-audit.md`
- `openspec/changes/2026-12-13-native-v2/audit/parity-matrix.md`

### Controlled scrcpy source integration

- `openspec/changes/2026-12-13-controlled-scrcpy-fork/proposal.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/design.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/tasks.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-audio-pipeline.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/scrcpy-v5.1-qt-rendering-interop.md`
- `openspec/changes/2026-12-13-controlled-scrcpy-fork/audit/third-party-license-inventory.md`

### Toolchain and upstream baseline

- `openspec/changes/2026-12-13-mingw64-toolchain-validation/`
- `openspec/changes/2026-12-13-mingw64-toolchain-validation/audit/scrcpy-baseline-result.md`
- `openspec/changes/2026-12-13-qt6-ucrt64-toolchain-prototype/`
- `openspec/changes/2026-12-13-scrcpy-windows-baseline-ci/`
- `openspec/changes/2026-12-13-audio-latency-benchmark/`

### Committed implementation/tooling reported by compare

- `src/native-v2/` contains a CMake/Qt Quick application skeleton, AppController, initial QML shell, device identity code and a test target.
- `third_party/scrcpy` is recorded as a pinned submodule; `third_party/patches/scrcpy/` contains the patch-series policy/manifest.
- `tools/audio_latency/` contains probe generation, recording analysis, aggregation and tests.
- GitHub Actions workflows exist for scrcpy Windows/MINGW64 baselines and Qt smoke builds.

These are repository-presence findings, not a claim that the native application is feature-complete or that physical-device acceptance has passed.

## Corrected audit document location

The baseline result referenced by `2026-12-13-controlled-scrcpy-fork/tasks.md` is stored under:

`openspec/changes/2026-12-13-mingw64-toolchain-validation/audit/scrcpy-baseline-result.md`

It is not under the controlled-fork change's own `audit/` directory. Future references must use the actual path.

## Current evidence boundaries

- The scrcpy v5.1 source audit is static source inspection.
- The repository contains CI workflow definitions and an audit document reporting a MINGW64 baseline build and 13/13 tests. Before relying on those results for release decisions, inspect the referenced workflow run and artifacts directly.
- A Qt smoke workflow/prototype is not equivalent to a complete native-v2 build, runtime validation, or device test.
- No claim is made here that the native engine, WASAPI output, Android device matrix, audio latency targets, installer, or full feature parity have passed.
- No new scrcpy source patch is introduced by this checkpoint.

## Recovery procedure

1. Read this checkpoint and the linked OpenSpec task files before continuing.
2. Confirm the latest branch head and current CI evidence from GitHub.
3. Resume with the next unchecked task in the relevant OpenSpec change.
4. For each independently completed step, update the relevant `tasks.md` and evidence/audit file, push it to `v2-native-architecture`, report the commit and links, then pause at that checkpoint.
5. Never modify protected branches without explicit user approval.
