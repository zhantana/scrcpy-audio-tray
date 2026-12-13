# Proposal: resolve the local ADB executable without bundling it

## Context

The typed AdbClient now accepts only a validated ADB executable and preserves the shared Windows ADB server for operational commands. It currently requires an explicit absolute path. The application needs a deterministic way to find the user's existing Android Platform Tools installation while respecting the personal-use-first, no-runtime-bundling decision.

## Goals

1. Resolve ADB from a configured path, ANDROID_SDK_ROOT, ANDROID_HOME, the standard Windows Android SDK location, then PATH.
2. Keep the source of the selected binary visible in AdbBinaryInfo.
3. Probe each candidate with --version using TerminateTree before allowing the AdbClient persistent-child policy.
4. Continue to the next candidate when a path is missing, invalid or incompatible.
5. Never download or bundle ADB automatically.

## Non-goals

- Android Studio installation discovery through registry scraping.
- Installing or updating Android SDK components.
- Modifying PATH or user environment variables.
- Choosing a binary based only on its filename without a successful version probe.

## Acceptance

- Candidate priority is deterministic and deduplicated.
- Explicit configured path wins when valid.
- Invalid candidates produce diagnostics and do not enable persistent-child policy.
- PATH fallback is supported.
- Unit tests use injected environment/candidate paths and the fake adb.exe fixture.
