# Design: Windows scrcpy v5.1 baseline CI

## Source

The workflow must initialize `third_party/scrcpy` at the superproject's gitlink commit, currently `3d624f8bab1295f3e8afc104296024128f62189a`.

## Build approach

- Runner: Windows x64.
- Environment: MSYS2 UCRT64.
- Build tools: GCC, Meson, Ninja and pkgconf from the UCRT64 environment.
- Runtime/build dependencies: SDL3, FFmpeg and libusb from UCRT64 packages.
- Configure the upstream Meson build in portable mode and pass a verified prebuilt server path, avoiding an Android SDK dependency in the Windows host job. The workflow copies the checksum-verified artifact into the submodule root as an untracked build input, then passes its basename (`scrcpy-server-v5.1`). Upstream `server/meson.build` prefixes relative paths with `../`, which resolves this file from its `server/` source directory to the submodule root. This avoids Windows drive-letter/absolute-path handling and avoids ambiguous relative paths across the superproject/submodule boundary.
- Keep D3D11VA enabled to exercise the Windows hardware-decoding compilation path.
- Build a debug configuration because upstream `app/meson.build` only defines its test executables when `buildtype == debug`; run `meson test` there.
- Build a separate release configuration and run `scrcpy --version` and `scrcpy --help` against the release executable.

## Server artifact integrity

Download only from the official Genymobile/scrcpy v5.1 release URL and verify SHA-256 against the value documented by the pinned upstream `doc/build.md`:
`7adb82c9634e015df3b34d7eef44a2a0fde4cd2a5d302a886e438e47f15c1739`.

## Evidence

Upload a text report containing:
- git submodule commit;
- Windows runner image and architecture;
- compiler and build tool versions;
- installed MSYS2 package versions;
- server artifact SHA-256;
- Meson configuration summary;
- test results and smoke-check output.

## Limitations

MSYS2 package repositories are rolling. This first workflow is a toolchain smoke test and records exact installed package versions, but does not yet guarantee reproducible builds months later. A later dependency-lock change must pin package snapshots or use upstream's source-build scripts with verified archive hashes.

## Security

Use official action references, official upstream release URLs, checksum verification, least-privilege workflow permissions, and no repository secrets. Trigger only on relevant branch pushes, pull requests targeting this development branch, and manual dispatch.
