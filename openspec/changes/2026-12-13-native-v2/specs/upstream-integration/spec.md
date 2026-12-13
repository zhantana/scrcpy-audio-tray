# Upstream integration and licensing specification

## Requirement: Controlled upstream source reuse

The native backend MAY reuse or maintain a fork of upstream scrcpy host-side components only through an explicit OpenSpec change. The project MUST NOT silently modify an upstream release archive or vendor an untracked local patch.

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
