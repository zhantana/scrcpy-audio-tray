# Proposal: make MSYS2 package lock parsing line-ending safe

## Why

The scrcpy MINGW64 CI run 49080817055 failed in `verify_msys2_lock.sh`. The log showed expected and installed package versions that appeared identical, but the comparison reported mismatches. The lock file is checked out on Windows and may contain CRLF line endings; Bash `read` preserves the trailing carriage return in the final field, causing a false mismatch.

## Scope

- Normalize CRLF line endings for each parsed package-lock record without changing package names or version values.
- Preserve strict exact version comparison and fail-closed behavior.
- Add deterministic shell-level regression coverage for LF and CRLF lock files, matching versions, mismatched versions, missing packages, and comments/blank lines.
- Re-run both MINGW64 workflows and archive actual verification output.

## Non-goals

- Do not weaken or skip package version checks.
- Do not change pinned package versions.
- Do not claim a complete reproducible toolchain until the clean CI runs pass.

## Acceptance criteria

- The checker accepts identical installed/expected versions for both LF and CRLF lock files.
- The checker rejects a true version mismatch and a missing package.
- The checker emits the final success marker only when every non-comment lock entry matches.
- scrcpy and Qt MINGW64 CI runs execute the checker successfully.
