# Proposal: controlled scrcpy source modifications

## Why

The native v2 architecture may require changes to scrcpy host-side code and, if protocol or Android capture behavior requires it, its Android server component. The existing project-wide prohibition on modifying scrcpy source prevents this architecture from being implemented and conflicts with the user's explicit authorization to modify upstream source.

## What changes

- Replace the absolute source-modification prohibition with a controlled, auditable upstream integration policy.
- Permit a maintained fork and local patches when an OpenSpec change describes the reason, scope, compatibility impact and rollback.
- Require exact upstream repository, release tag and commit pinning; preserve copyright and license notices.
- Require host/server protocol compatibility tests whenever either side changes.
- Keep the official upstream release as the reference baseline and preserve a known-good fallback.
- Require dependency/license review, reproducible build inputs, patch tracking and update/rebase procedure before shipping.

## Scope

This change authorizes source modification as a project capability. It does not itself change scrcpy code, select a specific patch, establish performance claims, or approve an unreviewed release for distribution.

## Risks

- Upstream changes may introduce protocol, device compatibility or media regressions.
- License obligations differ by component and build configuration.
- A local fork may drift from upstream and increase maintenance cost.

## Acceptance

- Project rules consistently permit controlled source modification.
- Every future patch is traceable to a pinned upstream revision and an OpenSpec change.
- The official baseline and rollback path remain available.
- No source change is merged without relevant build, protocol and regression evidence.
