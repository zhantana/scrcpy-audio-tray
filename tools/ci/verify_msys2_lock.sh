#!/usr/bin/env bash
set -euo pipefail

lock_file="${1:?usage: verify_msys2_lock.sh <lock-file>}"
if [[ ! -f "$lock_file" ]]; then
    echo "Package lock not found: $lock_file" >&2
    exit 2
fi

failed=0
while read -r package expected _; do
    [[ -z "${package:-}" ]] && continue
    case "$package" in \\#*) continue ;; esac
    if ! actual_line="$(pacman -Q "$package" 2>/dev/null)"; then
        echo "MISSING: $package (expected $expected)" >&2
        failed=1
        continue
    fi
    actual="${actual_line##* }"
    if [[ "$actual" != "$expected" ]]; then
        echo "VERSION MISMATCH: $package expected=$expected actual=$actual" >&2
        failed=1
    else
        echo "OK: $package $actual"
    fi
done < "$lock_file"

if [[ "$failed" -ne 0 ]]; then
    echo "MSYS2 package lock verification failed." >&2
    exit 1
fi

echo "MSYS2 critical package lock verified."
