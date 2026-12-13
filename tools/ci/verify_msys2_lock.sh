#!/usr/bin/env bash
set -euo pipefail

lock_file="${1:?usage: verify_msys2_lock.sh <lock-file>}"
if [[ ! -f "$lock_file" ]]; then
    echo "Package lock not found: $lock_file" >&2
    exit 2
fi

failed=0
while read -r package expected _; do
    # Git checkouts and Windows-hosted pacman output may use CRLF.
    package="${package%$'\r'}"
    expected="${expected%$'\r'}"
    [[ -z "${package:-}" ]] && continue
    case "$package" in [#]*) continue ;; esac
    if ! actual="$(pacman -Q "$package" 2>/dev/null | awk '{print $2}')"; then
        echo "MISSING: $package (expected $expected)" >&2
        failed=1
        continue
    fi
    actual="${actual%$'\r'}"
    if [[ "$actual" != "$expected" ]]; then
        printf 'VERSION MISMATCH: %s expected=%s actual=%s\n' "$package" "$expected" "$actual" >&2
        failed=1
    else
        printf 'OK: %s %s\n' "$package" "$actual"
    fi
done < "$lock_file"

if [[ "$failed" -ne 0 ]]; then
    echo "MSYS2 package lock verification failed." >&2
    exit 1
fi

echo "MSYS2 critical package lock verified."
