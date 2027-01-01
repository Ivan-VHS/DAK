#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

command -v jq >/dev/null 2>&1 || {
  printf '%s\n' "error: jq is required to validate product manifests" >&2
  exit 2
}

os_manifest="products/dak-os/product.v1.json"
anthem_manifest="products/dak-anthem/product.v1.json"
boundary_contract="products/shared/contracts/product-boundary.v1.json"

for file in "$os_manifest" "$anthem_manifest" "$boundary_contract"; do
  [[ -s "$file" ]] || {
    printf 'error: missing or empty contract: %s\n' "$file" >&2
    exit 1
  }
  jq -e . "$file" >/dev/null
done

jq -e '.schema_version == "1.0.0" and .product_id == "dak-os" and (.source_ownership.owned_roots | length > 0)' "$os_manifest" >/dev/null
jq -e '.schema_version == "1.0.0" and .product_id == "dak-anthem" and (.source_ownership.owned_roots | length > 0)' "$anthem_manifest" >/dev/null
jq -e '.schema_version == "1.0.0" and .contract_id == "dak-product-boundary"' "$boundary_contract" >/dev/null

mapfile -t os_roots < <(jq -r '.source_ownership.owned_roots[]' "$os_manifest")
mapfile -t anthem_roots < <(jq -r '.source_ownership.owned_roots[]' "$anthem_manifest")

for root in "${os_roots[@]}" "${anthem_roots[@]}"; do
  [[ -d "$root" ]] || {
    printf 'error: declared product source root does not exist: %s\n' "$root" >&2
    exit 1
  }
done

for os_root in "${os_roots[@]}"; do
  for anthem_root in "${anthem_roots[@]}"; do
    if [[ "$os_root" == "$anthem_root" ||
          "$os_root" == "$anthem_root/"* ||
          "$anthem_root" == "$os_root/"* ]]; then
      printf 'error: product source roots overlap: %s <-> %s\n' "$os_root" "$anthem_root" >&2
      exit 1
    fi
  done
done

legacy_path="$(jq -r '.legacy_edges[0].provider_path' "$boundary_contract")"
[[ -d "$legacy_path" ]] || {
  printf 'error: recorded legacy dependency path is missing: %s\n' "$legacy_path" >&2
  exit 1
}

printf '%s\n' "DAK_PRODUCT_BOUNDARIES:PASS"
printf '  DAK OS roots: %s\n' "${#os_roots[@]}"
printf '  DAK Anthem roots: %s\n' "${#anthem_roots[@]}"
printf '  recorded legacy edge: %s\n' "$legacy_path"
