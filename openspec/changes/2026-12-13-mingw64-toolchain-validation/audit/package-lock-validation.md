# MINGW64 package-lock verifier validation

Date: 2026-12-13

## First CI result

The first package-lock CI run (Qt run 49080045994) failed before checking versions because Bash parsed the inline `#*` pattern in a `[[ ... ]] &&` expression as a comment, producing:

```text
unexpected argument `newline' to conditional binary operator
```

## Correction

The verifier now handles comment lines with a separate `case "$package" in [#]*)` branch, avoiding the ambiguous inline pattern.

## Local shell regression

The corrected script was run in a Linux shell with a stub `pacman -Q` command and a two-entry lock file. Both package versions matched and the script returned success.

## CI status

The corrected verifier is now included in both MINGW64 workflows. The next CI runs must pass the real MSYS2 package checks before the lock task can be marked complete.


## Second CI result: version strings retained a trailing newline

Run 49080166732 executed the corrected parser but reported every package as a version mismatch even though the displayed versions were identical. Root cause: Bash parameter expansion retained the newline from `pacman -Q` command substitution.

The verifier now extracts the version with `awk '{print $2}'`, removing the line terminator before comparison. The local mock-pacman regression was rerun and passed. The next MINGW64 Qt/scrcpy workflow runs will validate the corrected comparison against the real package database.
