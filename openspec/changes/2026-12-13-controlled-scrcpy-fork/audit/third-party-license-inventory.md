# scrcpy v5.1 third-party dependency and license inventory (initial)

Audit date: 2026-12-13  
Pinned upstream: Genymobile/scrcpy v5.1, commit `3d624f8bab1295f3e8afc104296024128f62189a`.

This is an engineering inventory, not legal advice. It identifies the upstream Windows release dependencies and license families that must be included in our own redistribution review. The exact final binary linkage and packaging must be checked against the build we actually ship.

## 1. Dependencies in upstream Windows release build

The pinned `release/build_windows.sh` invokes the following dependency scripts with shared linkage:

| Component | Pinned upstream script version | Packaging/build observation | License family to preserve |
|---|---:|---|---|
| FFmpeg | 9.1 | Built as shared libraries; configure enables selected decoders, parsers, muxers, swresample, dav1d; no explicit `--enable-gpl` or `--enable-nonfree` in the reviewed script | LGPL 2.1+ for the reviewed default configuration; re-check exact enabled components and configure output |
| SDL | 3.4.22 | Built as shared libraries | SDL zlib-style license |
| dav1d | 1.5.5 | Built statically into the FFmpeg dependency set | BSD 2-Clause |
| libusb | 1.0.30 | Built as shared library | LGPL 2.1 |
| Android platform-tools / ADB | 37.0.4 | Windows ADB binaries and two DLLs copied into the release directory | Google/Android platform-tools redistribution terms; exact notice still to be verified |

The upstream release script copies the project `LICENSE`, dependency DLLs and ADB files into the Windows distribution. The reviewed packaging script does not show a separate per-dependency notices directory. Our distribution must independently provide all required notices and license texts rather than blindly copying this packaging pattern.

## 2. Verified upstream license files

- scrcpy root `LICENSE`: Apache License 2.0.
- FFmpeg 9.1 source `COPYING.LGPLv2.1`: GNU LGPL 2.1 text. The exact license applicable to the built library depends on enabled components and configuration; verify no GPL/nonfree component is enabled in the final build.
- SDL 3.4.22 `LICENSE.txt`: SDL's zlib-style permissive license.
- dav1d 1.5.5 `COPYING`: BSD 2-Clause.
- libusb 1.0.30 `COPYING`: GNU LGPL 2.1.

## 3. Build-time dependencies

- Gradle wrapper 9.6.0 and Android Gradle Plugin 9.5.3 are build-time dependencies for the Android server.
- Android compile/build tools are build-time SDK components.
- The server module's reviewed Gradle dependency list includes JUnit 4.13.2 for tests.
- These are not automatically runtime redistributables; include them only if the final package actually redistributes them.

## 4. Candidate Qt desktop framework licensing\n\nThe Qt Quick prototype passed under both MSYS2 UCRT64 and MINGW64. The MINGW64 CI package set used Qt Base 6.12.1-2, Qt Declarative 6.12.1-1 and Qt ShaderTools 6.12.1-1. The official MSYS2 package metadata lists Qt Base licenses including LGPL-3.0-only with the Qt GPL exception, AFL-2.1, Apache-2.0, BSD-3-Clause, GFDL and GPL components; Qt Declarative lists LGPL-3.0-only with the Qt GPL exception, BSD-3-Clause, GFDL and GPL components. These are aggregate package license identifiers, not proof that every listed component is shipped by our application. See the package metadata for [Qt Base](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-qt6-base) and [Qt Declarative](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-qt6-declarative). This is not a final bill of materials for the application. The exact Qt modules, QML plugins, styles and transitive runtime libraries must be captured from the actual release package.\n\nIf Qt is used under LGPLv3, distribution must preserve notices and license texts and satisfy the applicable LGPL relinking/replacement and installation-information obligations for the chosen distribution model. A commercial Qt license is an alternative only if separately acquired.\n\n## 5. Obligations and packaging controls to implement

1. Ship a `THIRD-PARTY-NOTICES.txt` or equivalent containing each redistributed component, exact version, copyright notices and license text.
2. Preserve Apache-2.0 scrcpy copyright and license notices in source distributions and the binary package.
3. For LGPL components (FFmpeg and libusb), verify the selected shared/static linkage and provide the corresponding license text, source availability and any required relinking/replacement mechanism or materials for the exact distribution model.
4. Preserve the dav1d BSD notice in documentation and/or other binary distribution materials.
5. Preserve SDL's license notice and avoid implying the upstream authors endorse our product.
6. Verify Google platform-tools/ADB redistribution terms and include any required notices before bundling ADB.
7. Record the exact dependency versions, archive hashes, build flags, DLL list and notice files for each release artifact.
8. Re-run this inventory whenever an upstream version or dependency build option changes.

## 6. Open items

- [ ] Verify Android platform-tools 37.0.4 license/redistribution notices from Google's official package.
- [ ] Capture the actual FFmpeg configure summary and confirm the exact license configuration for our Windows build.
- [ ] Inspect the final DLL inventory and confirm whether any transitive runtime libraries need notices.
- [ ] Decide whether our release will use shared or static linkage for each LGPL component, then implement a compliant packaging strategy.
- [ ] Generate and validate the final third-party notices bundle.

No legal compliance conclusion is made until these items are resolved against the actual release artifact.
