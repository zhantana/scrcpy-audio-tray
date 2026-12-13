# Design: line-ending-safe MSYS2 package lock parsing

## Parsing behavior

The lock checker reads a whitespace-separated package/version record. Normalize a trailing carriage return from both parsed fields before invoking pacman or comparing values:

- `package=${package%$'\\r'}`
- `expected=${expected%$'\\r'}`

Do not trim arbitrary characters or normalize version punctuation. Exact equality remains mandatory.

## Regression coverage

Use a fake `pacman` executable placed first on PATH so tests are deterministic and do not require MSYS2 installation. It should implement `pacman -Q <package>` and return controlled package/version pairs.

Test LF and CRLF files, blank/comment lines, exact match, mismatch and missing package. Ensure failure cases do not print the final success marker.

## CI integration

Run the shell regression test before the real package lock check in both MINGW64 workflows. The real check remains the gate before compilation.
