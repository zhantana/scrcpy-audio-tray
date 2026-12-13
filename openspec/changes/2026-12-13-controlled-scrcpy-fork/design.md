# Design: controlled scrcpy source integration

## Source of truth

Use the official Genymobile/scrcpy repository as upstream. Every integration branch records:
- upstream URL;
- release tag and immutable commit SHA;
- exact local patch series and rationale;
- affected host/server components;
- license and copyright notices;
- build toolchain and dependency versions.

Never patch an unpacked release binary or modify a dependency cache in place.

## Repository layout

The implementation proposal will choose and document one of these layouts after inspecting upstream build requirements:
1. a pinned Git submodule/subtree plus a maintained patch series; or
2. a dedicated fork repository with this application repository recording the exact fork commit.

The chosen layout must make upstream diff and rebase review reproducible. Do not copy an arbitrary subset of source files without preserving their license context and required build files.

## Patch boundaries

Prefer host-side changes when they can satisfy the requirement. Modify Android server code only when a host-only change cannot provide the required behavior, and version the host/server protocol together.

Keep application-specific product policy in the application layer rather than embedding it into generic upstream media code where possible.

## Build and verification

- Pin the upstream tag/commit and all fetched dependencies.
- Verify hashes for release artifacts and generated binaries.
- Build host and Android server components from the same pinned source revision.
- Run protocol compatibility, USB/Wi-Fi discovery, audio-only, audio+video, codec fallback, reconnect, stop/start, and device matrix tests.
- Compare against the untouched official release baseline.
- Record performance results as measured data, including environment and test procedure.
- Preserve a known-good official scrcpy release and a documented runtime fallback during migration.

## Licensing and distribution

Before distributing binaries, inventory the license for each compiled/linked component and the selected build options. Preserve notices and fulfill source availability or other obligations where applicable. Qt, FFmpeg, SDL, Android server dependencies and Windows packaging must each be reviewed independently.

## Security and maintenance

- Review upstream security fixes before rebasing.
- Keep local patches minimal and independently reviewable.
- Do not include credentials, device identifiers or private logs in upstream issue reports.
- Define an owner and update cadence for every long-lived patch.


## Selected source layout (2026-12-13)

Select a pinned Git submodule at `third_party/scrcpy`, pointing directly to the official Genymobile/scrcpy repository at the immutable v5.1 commit `3d624f8bab1295f3e8afc104296024128f62189a`.

Rationale:
- preserves exact upstream ancestry and allows a clean upstream diff;
- avoids maintaining a copied, incomplete source snapshot;
- records the exact source revision in the superproject Git tree;
- allows local modifications to be represented as a small, reviewable patch series in this repository;
- leaves the official repository untouched.

The submodule is source-only; the application build must not blindly build the entire upstream CLI as the production application. The in-process engine extraction is governed by the separate `2026-12-13-scrcpy-host-engine-bridge` change.

Local patch policy:
- store patch files under `third_party/patches/scrcpy/`, ordered and named;
- maintain a manifest recording upstream commit, patch SHA-256, affected files and OpenSpec change;
- apply patches in a reproducible script/worktree, never by editing the submodule checkout without a corresponding patch;
- keep the upstream submodule checkout clean;
- update the pinned commit only through an explicit reviewed OpenSpec change.
