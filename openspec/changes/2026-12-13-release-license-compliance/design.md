# Design: phased, artifact-specific license and notices gate

## Confirmed distribution strategy

The user selected a two-stage plan:
1. **Primary: personal use on the user's own Windows computer.** Optimize for reliable local installation and operation. Do not publish binary installers or bundle third-party runtime dependencies for redistribution during this phase.
2. **Secondary: free public distribution.** Treat this as a separate release milestone requiring a complete artifact-specific license and notices review before publication.

Commercial distribution is not currently planned. This decision does not waive obligations that may apply to copying, modification, or redistribution; the actual activity and license terms govern.

## Inputs of record

- scrcpy source is pinned to Genymobile/scrcpy v5.1 commit `3d624f8bab1295f3e8afc104296024128f62189a` and carries Apache License 2.0.
- The upstream Windows release script builds SDL, FFmpeg and libusb as shared libraries, builds dav1d statically into the FFmpeg dependency set, and copies dependency DLLs and ADB files into its distribution directory.
- The current CI baseline is a MINGW64 build against package-managed FFmpeg/SDL/libusb, not an exact reproduction of every upstream release script build step.
- The current native-v2 CMake target links Qt Quick and Qt Quick Controls 2. The final Qt deployment module set is not yet defined.

## Phase A — personal-use engineering

- Build and test locally/CI; do not publish a binary installer or third-party runtime bundle as a release artifact.
- Maintain exact dependency provenance: package/source version, immutable source or package identity, license identifier, source URL and checksums where available.
- Keep required upstream license/copyright notices and mark modified upstream files with clear change notices.
- Prefer dependencies installed by the user or development environment when that is practical; distinguish build-time dependencies from runtime dependencies.
- Record the actual linked/deployed module set even when the current deliverable remains private.
- Do not claim that a private-use build is legally cleared by the CI package lock or by this engineering inventory.

## Phase B — free public distribution gate

For every redistributed executable, DLL, plugin, QML module, helper executable, Android server and runtime resource, capture:
- component name, exact version, source URL and immutable source/package identity;
- package archive and deployed-file SHA-256 values;
- declared license identifiers and the exact license/notice files;
- static or dynamic linkage and the binary that incorporates it;
- source offer / corresponding source / relinkable object material required by the applicable license and distribution model;
- whether the item is build-time only or shipped at runtime.

Use the actual release staging directory as the source of truth. Do not infer shipped components solely from package-manager installation lists.

The public release staging directory should include:
- `THIRD-PARTY-NOTICES.txt` with component/version/copyright/license summaries;
- `licenses/<component>/` with unmodified license texts and upstream NOTICE files;
- `licenses/manifest.json` with versions, PURLs where available, source references, checksums and linkage classification;
- `source-offer/` or a durable source-download reference and the required relinking materials for LGPL components, based on legal review.

Keep scrcpy's Apache-2.0 license and all required attribution notices. Preserve notices for SDL's permissive license and dav1d's BSD license. Treat FFmpeg and libusb as LGPL-covered until the exact build configuration and license declarations are verified. Treat Qt runtime modules individually: aggregate MSYS2 package license identifiers do not prove which Qt subcomponents are deployed. Verify Google's platform-tools/ADB redistribution terms before bundling ADB.

## Build and release gate

1. Stage the actual free-public-release candidate.
2. Enumerate imported DLLs, Qt plugins/QML modules, helper binaries and Android server payload.
3. Match every deployed file to a pinned package/source component and checksum.
4. Generate and validate notices and license text coverage.
5. Verify LGPL shared-library replacement/relinking and corresponding-source obligations for the actual distribution model.
6. Record any unresolved or ambiguous terms as release blockers and obtain appropriate legal review before public redistribution.

## Explicit limitations

The CI package lock is a build reproducibility control, not a license grant. A successful build or an upstream license inventory does not establish redistribution compliance. No final compliance assertion is allowed until the exact staged artifact and public distribution model have been reviewed.
