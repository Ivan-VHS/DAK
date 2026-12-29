#!/usr/bin/env bash
set -euo pipefail

repo_root="${1:-$PWD}"
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
expected_base="a854edf8d08a9a5e1a73fb7b327e81b9b001b05af829ccbe3eeda05d9ce594a1"

cd "$repo_root"
actual_base="$(git rev-parse HEAD)"
if [[ "$actual_base" != "$expected_base" ]]; then
  echo "Refusing automatic application: expected base $expected_base, found $actual_base" >&2
  echo "Review the patch against the current main branch before applying." >&2
  exit 2
fi

for patch in \
  "$script_dir/0001-fix-60hz-host-loop-and-render-purity.patch" \
  "$script_dir/0002-wire-host-clock-tests.patch" \
  "$script_dir/0003-host-loop-ci-and-audit.patch"; do
  git apply --check "$patch"
  git apply "$patch"
done

echo "Potreby 60 Hz host-loop patch set applied. Run the commands in 004-HOST-LOOP-60HZ.md."
