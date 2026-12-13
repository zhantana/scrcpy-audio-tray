#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
checker="$repo_root/tools/ci/verify_msys2_lock.sh"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/bin"

cat > "$tmp/bin/pacman" <<'PACMAN'
#!/usr/bin/env bash
set -euo pipefail
[[ "$1" == "-Q" && $# == 2 ]] || exit 2
case "$2" in
  pkg-ok) printf 'pkg-ok 1.2-3\n' ;;
  pkg-crlf) printf 'pkg-crlf 2.3-4\r\n' ;;
  pkg-bad) printf 'pkg-bad 1.2-3\n' ;;
  *) exit 1 ;;
esac
PACMAN
chmod +x "$tmp/bin/pacman"
export PATH="$tmp/bin:$PATH"

printf '# comment\n\npkg-ok 1.2-3\n' > "$tmp/lf.lock"
"$checker" "$tmp/lf.lock" > "$tmp/lf.out"
grep -q '^MSYS2 critical package lock verified\.$' "$tmp/lf.out"

printf '# comment\r\n\r\npkg-ok 1.2-3\r\n' > "$tmp/crlf.lock"
"$checker" "$tmp/crlf.lock" > "$tmp/crlf.out"
grep -q '^OK: pkg-ok 1.2-3$' "$tmp/crlf.out"
grep -q '^MSYS2 critical package lock verified\.$' "$tmp/crlf.out"

printf 'pkg-crlf 2.3-4\n' > "$tmp/crlf-command.lock"
"$checker" "$tmp/crlf-command.lock" > "$tmp/crlf-command.out"
grep -q '^OK: pkg-crlf 2.3-4$' "$tmp/crlf-command.out"
grep -q '^MSYS2 critical package lock verified\.$' "$tmp/crlf-command.out"

printf 'pkg-bad 1.2-4\n' > "$tmp/mismatch.lock"
if "$checker" "$tmp/mismatch.lock" > "$tmp/mismatch.out" 2>&1; then
    echo "Expected version mismatch to fail" >&2
    exit 1
fi
grep -q '^VERSION MISMATCH: pkg-bad expected=1.2-4 actual=1.2-3$' "$tmp/mismatch.out"
if grep -q '^MSYS2 critical package lock verified\.$' "$tmp/mismatch.out"; then
    echo "Mismatch case must not emit success marker" >&2
    exit 1
fi

printf 'pkg-missing 1.0-1\n' > "$tmp/missing.lock"
if "$checker" "$tmp/missing.lock" > "$tmp/missing.out" 2>&1; then
    echo "Expected missing package to fail" >&2
    exit 1
fi
grep -q '^MISSING: pkg-missing (expected 1.0-1)$' "$tmp/missing.out"
if grep -q '^MSYS2 critical package lock verified\.$' "$tmp/missing.out"; then
    echo "Missing-package case must not emit success marker" >&2
    exit 1
fi

echo "MSYS2 package lock parser tests passed (LF/CRLF lock and command output, match, mismatch, missing, comments, blank lines)."
