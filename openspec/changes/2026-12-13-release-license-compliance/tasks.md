# Tasks

- [x] 1. Confirm distribution strategy: personal Windows use is the primary target; free public distribution is a later, separate release phase. Commercial distribution is not currently planned.
- [ ] 2. Capture the exact Windows personal-use staging directory and enumerate all executables, DLLs, Qt plugins/QML modules, Android server files and resources.
- [ ] 3. Map every deployed file to an immutable source/package version, archive hash and license/NOTICE text.
- [ ] 4. Verify FFmpeg configuration and license mode; record its enabled components and its dav1d linkage.
- [ ] 5. Verify SDL, dav1d and libusb notices and linkage for the actual build.
- [ ] 6. Verify Qt runtime modules individually and document the applicable LGPL/GPL/commercial licensing path.
- [ ] 7. Verify official Google Android platform-tools/ADB redistribution terms before bundling ADB in any public package.
- [ ] 8. Generate THIRD-PARTY-NOTICES.txt, retained license texts and a machine-readable manifest from the staged artifact.
- [ ] 9. Preserve source/build configuration and any required relinkable materials so the later public release can satisfy applicable LGPL obligations.
- [ ] 10. Before free public distribution, obtain appropriate legal review and record release approval; unresolved redistribution terms block publication.

## Phased delivery

### Phase A — personal use (priority)
- Keep the package local/private; do not publish binary installers or bundled third-party runtime packages.
- Maintain a complete dependency/version/license/source inventory from the actual build.
- Prefer system-installed dependencies where practical; keep the build reproducible.
- Preserve upstream license and modification notices in the repository.
- Do not treat private use as a reason to discard provenance or licensing metadata.

### Phase B — free public distribution (later)
- Create a clean release staging directory and inventory every shipped file.
- Complete all license, NOTICE, source/relinking, attribution and redistribution-term checks.
- Include the required notices and source/relinking materials in the release package.
- Block publication until the artifact-specific review is complete.
