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


## Third attempt: source and test builds succeeded, smoke launch failed

Run 49077782478 used the staged-server path correction.

Passed:
- MSYS2 UCRT64 setup;
- pinned submodule revision check;
- official server SHA-256 check;
- Meson debug configuration;
- debug host-client compilation;
- upstream debug test step;
- Meson release configuration;
- release host-client compilation (84/84 Ninja build steps completed).

Failed:
- the first release executable smoke invocation returned exit code 127 when called as `build-scrcpy-release/app/scrcpy.exe`.
- The workflow had not yet captured the executable's dependency resolution or a direct `ls/test -f` check, so the exact cause was not proven from that run.

The next workflow revision adds:
- explicit executable existence and file listing checks;
- `ldd` dependency diagnostics;
- PATH capture;
- explicit `./build-scrcpy-release/app/scrcpy.exe` invocation.

Therefore the Windows source compilation is now proven for both debug and release configurations, and the upstream debug test command completed successfully; the version/help runtime smoke test remains unverified until the next run.


## Fourth attempt: native Windows runtime smoke diagnosis

Run 49078122570 again proved:
- Debug build and all 13 upstream tests passed.
- Release build completed all 84 Ninja steps, including D3D11VA source compilation.
- The executable exists (550,077 bytes) and `ldd` resolves FFmpeg, SDL3, libusb and the other named UCRT64 DLLs from `/ucrt64/bin`.
- The MSYS2 `ldd` report lists several `api-ms-win-crt-*.dll` API-set contracts as not found. This output alone does not prove Windows cannot resolve those contracts.
- `scrcpy --version` returned exit code 127 and produced an empty version output file; the process did not produce the expected startup banner.

The next workflow revision:
- builds and runs a trivial UCRT64 C executable to distinguish a general toolchain/runtime problem from a scrcpy-specific dependency problem;
- archives the scrcpy PE import table and dependency report;
- invokes scrcpy directly from native PowerShell with the UCRT64 DLL directory on PATH, so Windows loader diagnostics and the actual process exit code are visible.

No runtime success is claimed yet.


## Fifth attempt: Windows loader returned STATUS_ENTRYPOINT_NOT_FOUND

Run 49078539161 launched the executable from native PowerShell after adding the UCRT64 DLL directory to PATH. The process returned:

- decimal exit code: `-1073741511`
- NTSTATUS: `0xC0000139` (`STATUS_ENTRYPOINT_NOT_FOUND`)

This proves the earlier exit 127 was not merely a Bash path issue. The executable file exists and the loader starts, but an imported DLL entry point cannot be resolved. The prior `ldd` report showed unresolved API-set names, but does not identify the exact missing symbol.

The next run includes a trivial GCC/UCRT64 hello-world executable, its dependency report, and the scrcpy PE import table. This will distinguish a general UCRT64 runtime problem from a scrcpy/FFmpeg/SDL dependency problem. The exact missing entry point remains undetermined.


## Sixth attempt: UCRT hello-world isolation

Artifact from run 49078555520 confirms:
- The trivial GCC/UCRT64 hello-world executable ran successfully inside the MSYS2 UCRT64 shell and printed `UCRT64 runtime OK`.
- Its `ldd` output resolved only the normal Windows system libraries and `ucrtbase.dll`.
- The scrcpy PE import table directly lists UCRT API-set imports, including `api-ms-win-crt-private-l1-1-0.dll`, in addition to FFmpeg, SDL3 and libusb DLLs.
- The scrcpy dependency report resolves the named FFmpeg/SDL3/libusb DLLs from `/ucrt64/bin`, but the Windows process still exits with `0xC0000139`.

This narrows the issue to the scrcpy executable/import set or one of its linked components rather than a general failure to run UCRT64 programs. The exact missing symbol is still not identified. The MINGW64 validation is now running in parallel because it is the official scrcpy-documented MSYS2 Windows environment.
