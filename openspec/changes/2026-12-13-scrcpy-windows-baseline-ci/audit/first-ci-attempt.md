# First Windows baseline CI attempts

Date: 2026-12-13  
Workflow: `.github/workflows/scrcpy-v5.1-windows-baseline.yml`

## Attempts

- Run 49077056734 (workflow revision before debug/release split): failed during Meson configuration.
- Run 49077157657 (debug/release split revision): failed during Meson configuration.

## Checks that passed in both attempts

- Windows x64 GitHub Actions runner was allocated.
- Repository checkout and recursive scrcpy submodule checkout succeeded.
- The submodule HEAD matched `3d624f8bab1295f3e8afc104296024128f62189a`.
- The official v5.1 Android server download succeeded.
- SHA-256 matched `7adb82c9634e015df3b34d7eef44a2a0fde4cd2a5d302a886e438e47f15c1739`.
- MSYS2 UCRT64 setup completed and Meson began configuration.

## Root cause

The workflow initially passed `-Dprebuilt_server=scrcpy-server-v5.1`. In upstream `third_party/scrcpy/server/meson.build`, relative prebuilt-server paths are prefixed with `../` and resolved relative to the submodule's `server/` source directory. The resulting input was therefore searched inside the submodule rather than at the superproject root.

The configure error was:

```text
third_party/scrcpy/server/meson.build:19:4: ERROR: File ../scrcpy-server-v5.1 does not exist.
```

A second attempt passed `-Dprebuilt_server=../scrcpy-server-v5.1`, but the resulting `../../scrcpy-server-v5.1` was still resolved relative to the submodule source directory and pointed at `third_party/`, not the superproject root. That attempt failed for the same reason.\n\nThe current correction stages the already hash-verified artifact into the submodule root as an untracked build input, then passes `-Dprebuilt_server=scrcpy-server-v5.1`. Upstream's `../` prefix now resolves to the staged file at the submodule root. This is the third path strategy and still requires a successful CI run.

Meson also reported unavailable POSIX functions such as `nrand48`, `jrand48` and `reallocarray` during feature detection. These were reported as `NO` checks and were not the fatal error in either run.

## Current status

- Workflow path correction committed as `980f85a1b54156829aa23d88f77a2a7210dab11a`.
- A new run must complete before the build is considered successful.
- No upstream C source was modified.
- No compile, unit-test, device, or performance result is claimed from these failed attempts.
