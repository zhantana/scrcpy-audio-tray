# First MINGW64 validation attempts

Date: 2026-12-13

## scrcpy run 49078950131

MSYS2 MINGW64 system update succeeded, but the package-install command failed with:

```text
error: target not found: mingw-w64-x86_64-libusb
```

The official MSYS2 package metadata still lists the package as `mingw-w64-x86_64-libusb`, version 1.0.30-1, LGPL-2.1, SHA-256 `124edc26b009678a4c5e759481a364abf63ed7f2f49a53092e8bd0a47c0c0740`. The CI sync database did not expose the package at install time. The workflow now downloads that exact official package archive, verifies SHA-256, and installs it with `pacman -U`. This pins the libusb build input instead of silently dropping USB support.

## Qt run 49078964658

The MINGW64 Qt packages installed successfully and the toolchain version capture step completed. CMake configuration failed because the workflow referenced a nonexistent `experiments/qt6-mingw64-smoke` directory. The prototype is intentionally shared at `experiments/qt6-ucrt64-smoke`; the workflow has been corrected to use that exact path and executable name.

## Current status

Neither first attempt provides a MINGW64 compile/runtime result. The corrected workflows must complete before selecting MINGW64.


## Second scrcpy attempt: libusb was not installed

Run 49079095251 reached Meson configuration but failed because `pkg-config` could not find `libusb-1.0.pc`. The intended manual-download/install step had not actually been inserted into the workflow: the previous automated edit targeted a non-existent step name, so the package was removed from the setup list but never installed.

The workflow now explicitly adds the verified download and `pacman -U` installation after the server artifact step, then records `pacman -Q mingw-w64-x86_64-libusb` and `pkg-config --modversion libusb-1.0` before Meson configuration. The next run is the first one that actually executes this package installation.


## Third scrcpy attempt: mirror redirector blocked by Cloudflare

Run 49079343102 executed the newly inserted package download step, but `mirror.msys2.org` returned a Cloudflare browser-verification challenge to the hosted runner. The hash verification correctly failed and stopped the build.

The workflow now downloads from the MSYS2 primary package repository `repo.msys2.org` directly, as recommended by the official MSYS2 mirror documentation, rather than the geo-redirector. The package SHA-256 check remains mandatory.
