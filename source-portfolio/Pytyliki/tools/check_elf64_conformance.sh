#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
cc="${CC:-cc}"
for tool in "$cc" readelf objdump nm sha256sum cmp; do
  command -v "$tool" >/dev/null 2>&1 || {
    printf 'missing required tool: %s\n' "$tool" >&2
    exit 2
  }
done

machine="$("$cc" -dumpmachine 2>/dev/null || true)"
case "$machine" in
  x86_64-*|amd64-*) ;;
  *)
    printf 'expected an x86_64 compiler target, got: %s\n' "$machine" >&2
    exit 2
    ;;
esac

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/first" "$tmp/second"
source="$root/tests/fixtures/abi/x86_64_layout_probe.c"
flags=(-std=c11 -O2 -Wall -Wextra -Werror -pedantic -ffreestanding
       -fno-stack-protector -fno-pie -fno-ident -fno-common -g0
       -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-red-zone
       "-I$root/src" "-ffile-prefix-map=$root=.")

"$cc" "${flags[@]}" -c "$source" -o "$tmp/first/probe.o"
"$cc" "${flags[@]}" -c "$source" -o "$tmp/second/probe.o"
"$cc" "${flags[@]}" -fno-builtin -c "$root/src/abi_layout.c" -o "$tmp/first/layout-core.o"
"$cc" "${flags[@]}" -fno-builtin -c "$root/src/abi_layout.c" -o "$tmp/second/layout-core.o"

header="$(readelf -h "$tmp/first/probe.o")"
grep -q 'Class:.*ELF64' <<<"$header"
grep -q 'Data:.*little endian' <<<"$header"
grep -q 'Machine:.*X86-64' <<<"$header"
symbols="$(nm -g --defined-only "$tmp/first/probe.o")"
grep -q 'pytyliki_abi_probe' <<<"$symbols"
grep -q 'pytyliki_layout_probe' <<<"$symbols"
sections="$(objdump -h "$tmp/first/probe.o")"
grep -q '[.]text' <<<"$sections"
grep -q '[.]rodata' <<<"$sections"

undefined_symbols="$(nm -u "$tmp/first/layout-core.o")"
test -z "$undefined_symbols"
cmp "$tmp/first/probe.o" "$tmp/second/probe.o"
cmp "$tmp/first/layout-core.o" "$tmp/second/layout-core.o"
probe_hash="$(sha256sum "$tmp/first/probe.o" | cut -d ' ' -f 1)"
core_hash="$(sha256sum "$tmp/first/layout-core.o" | cut -d ' ' -f 1)"
test "$probe_hash" = "$(sha256sum "$tmp/second/probe.o" | cut -d ' ' -f 1)"
test "$core_hash" = "$(sha256sum "$tmp/second/layout-core.o" | cut -d ' ' -f 1)"

printf 'PYTYLIKI_ELF64_CONFORMANCE:PASS probe_sha256=%s core_sha256=%s no_undefined_symbols=yes\n' "$probe_hash" "$core_hash"
