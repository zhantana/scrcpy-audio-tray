# Proposal: release license and notices compliance gate

## Why

The native v2 direction combines the pinned Apache-2.0 scrcpy source with FFmpeg, SDL, dav1d, libusb, Android platform-tools/ADB and Qt 6 runtime components. The current inventory identifies likely license families, but it is not yet tied to the exact binaries and modules that a release would ship. A release must not rely on a generic dependency list or on upstream packaging behavior as proof of compliance.

## Scope

Create a reproducible, artifact-specific third-party inventory and notices package for the Windows release candidate. Preserve source licenses and notices, identify exact dynamic/static linkage, capture component versions and hashes, and define the required source/relinking materials for LGPL-covered components under the selected distribution model.

This change is a release gate. It does not provide legal advice or declare legal compliance without review.

## Out of scope

- Changing scrcpy, FFmpeg, SDL, Qt or other upstream licenses.
- Choosing a commercial Qt license without an explicit procurement decision.
- Shipping a release artifact before the inventory and obligations are reviewed.
- Replacing dependencies solely to avoid documenting their licenses.

## Acceptance

A release candidate has a machine-generated dependency inventory, a human-readable notices bundle, retained license texts, exact build/linkage evidence, and a reviewed distribution checklist. Unresolved redistribution terms block release.
