# Upstream integration and licensing specification

## Requirement: Controlled upstream source reuse

The native backend MAY modify, reuse, vendor or maintain a fork of upstream scrcpy host-side and Android server components through an explicit OpenSpec change. The project MUST NOT silently modify an upstream release archive, dependency cache or vendor an untracked local patch. The untouched official release MUST remain available as a comparison and rollback baseline.

### Scenario: Upstream code is reused
- WHEN a scrcpy source component is copied, linked, patched or forked
- THEN the change MUST record the exact upstream repository, tag/commit, file/module scope and local patch set
- AND preserve copyright headers, license files and required notices
- AND document the update/rebase procedure.

### Scenario: Android server is modified
- WHEN Android server behavior or protocol is changed
- THEN host and server protocol versions MUST be versioned and tested together
- AND compatibility with the selected upstream baseline MUST be documented.

### Scenario: Upstream update is proposed
- WHEN a new scrcpy release is evaluated
- THEN the project MUST run protocol, media, device compatibility and performance regression tests before adoption
- AND MUST retain a known-good rollback version.

## Requirement: Controlled source build and protocol pairing

Any maintained scrcpy fork MUST pin an immutable upstream tag and commit, retain a reviewable patch series, and document build inputs and rollback. Host and Android server protocol changes MUST be versioned and tested together. Host-only changes SHOULD be preferred when they satisfy the requirement; server modifications require an explicit technical rationale.

### Scenario: Reproducible fork build
- WHEN a fork build is prepared
- THEN the build MUST identify its upstream commit and exact local patches
- AND MUST be reproducible from a clean checkout with pinned dependencies.

### Scenario: Rollback to official baseline
- WHEN a fork regression blocks a release
- THEN the application MUST be able to return to the recorded untouched official baseline
- AND the rollback procedure MUST be documented and tested.

## Requirement: Third-party dependency compliance

Every shipped third-party dependency MUST have a recorded version, source, license, binary hash and update policy.

### Scenario: Qt and FFmpeg distribution
- WHEN Qt, FFmpeg, SDL or another third-party library is shipped
- THEN the release process MUST verify the selected module licenses and distribution obligations
- AND include the required notices and source-offer materials where applicable.

### Scenario: Reproducible release
- WHEN a release is built
- THEN dependencies MUST be fetched from approved sources at pinned versions
- AND integrity MUST be checked before packaging.
