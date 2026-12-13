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
