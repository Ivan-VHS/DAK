#!/usr/bin/env bash
set -euo pipefail
: "${PROJECT:?}" "${CHANNEL:?}" "${VERSION:?}" "${REGISTRY_REF:?}" "${REGISTRY_DIGEST:?}" "${SOURCE_REPOSITORY:?}" "${SOURCE_REF:?}" "${SOURCE_SHA:?}" "${DELIVERY_DIR:?}"
for tool in aws jq sha256sum; do command -v "$tool" >/dev/null; done
endpoints=(); buckets=(); bases=()
for n in 1 2 3; do
  ev="DAK_S3_ENDPOINT_$n"; bv="DAK_S3_BUCKET_$n"; pv="DAK_S3_PUBLIC_BASE_$n"
  endpoint="${!ev:-}"; bucket="${!bv:-}"; public_base="${!pv:-}"
  [[ -n "$endpoint" && -n "$bucket" && "$endpoint" == https://* && "$public_base" == https://* ]] || { echo "All three replicas need HTTPS API endpoints, buckets and public download bases." >&2; exit 2; }
  endpoints+=("$endpoint"); buckets+=("$bucket"); bases+=("${public_base%/}")
done
[[ "${endpoints[0]}" != "${endpoints[1]}" && "${endpoints[0]}" != "${endpoints[2]}" && "${endpoints[1]}" != "${endpoints[2]}" ]] || { echo "Replica endpoints must be independent." >&2; exit 2; }
[[ "${bases[0]}" != "${bases[1]}" && "${bases[0]}" != "${bases[2]}" && "${bases[1]}" != "${bases[2]}" ]] || { echo "Public download bases must be independent." >&2; exit 2; }
bundle="$DELIVERY_DIR/release-bundle.tar.gz"; manifest="$DELIVERY_DIR/delivery-manifest.json"; sums="$DELIVERY_DIR/SHA256SUMS"
for f in "$bundle" "$manifest" "$sums"; do [[ -s "$f" ]] || { echo "Missing $f" >&2; exit 2; }; done
bundle_sha="$(sha256sum "$bundle" | awk '{print $1}')"; bundle_size="$(stat -c '%s' "$bundle")"
bundle_key="artifacts/$PROJECT/$VERSION/release-bundle.tar.gz"; manifest_key="artifacts/$PROJECT/$VERSION/delivery-manifest.json"; sums_key="artifacts/$PROJECT/$VERSION/SHA256SUMS"
work="$(mktemp -d)"; trap 'rm -rf "$work"' EXIT
put_immutable() {
  local endpoint="$1" bucket="$2" key="$3" file="$4" temp
  temp="$work/check-$(printf '%s' "$key" | sha256sum | cut -c1-16)"
  if aws --endpoint-url "$endpoint" s3api head-object --bucket "$bucket" --key "$key" >/dev/null 2>&1; then
    aws --endpoint-url "$endpoint" s3 cp "s3://$bucket/$key" "$temp" --only-show-errors
    cmp -s "$file" "$temp" || { echo "Immutable object collision: $key" >&2; exit 3; }
  else
    aws --endpoint-url "$endpoint" s3 cp "$file" "s3://$bucket/$key" --only-show-errors
  fi
  aws --endpoint-url "$endpoint" s3 cp "s3://$bucket/$key" "$temp" --only-show-errors
  cmp -s "$file" "$temp" || { echo "Read-after-write verification failed: $key" >&2; exit 3; }
}
old_feed="$work/old-latest.json"; delta_file=""; delta_key=""; delta_descriptor="[]"
if aws --endpoint-url "${endpoints[0]}" s3 cp "s3://${buckets[0]}/feeds/$PROJECT/$CHANNEL/latest.json" "$old_feed" --only-show-errors 2>/dev/null; then
  old_project="$(jq -r '.project // empty' "$old_feed")"; old_channel="$(jq -r '.channel // empty' "$old_feed")"
  old_key="$(jq -r '.artifact.bundle_key // empty' "$old_feed")"; old_sha="$(jq -r '.artifact.sha256 // empty' "$old_feed")"
  if [[ "$old_project" == "$PROJECT" && "$old_channel" == "$CHANNEL" && "$old_sha" =~ ^[0-9a-f]{64}$ ]] && command -v xdelta3 >/dev/null; then
    old_bundle="$work/previous.tar.gz"
    if aws --endpoint-url "${endpoints[0]}" s3 cp "s3://${buckets[0]}/$old_key" "$old_bundle" --only-show-errors 2>/dev/null && [[ "$(sha256sum "$old_bundle" | awk '{print $1}')" == "$old_sha" ]]; then
      old_version="$(jq -r '.version' "$old_feed")"
      delta_file="$DELIVERY_DIR/delta-from-$old_version.vcdiff"; delta_key="artifacts/$PROJECT/$VERSION/delta-from-$old_version.vcdiff"
      xdelta3 -e -s "$old_bundle" "$bundle" "$delta_file"
      xdelta3 -d -s "$old_bundle" "$delta_file" "$work/reconstructed.tar.gz"
      cmp -s "$bundle" "$work/reconstructed.tar.gz" || { echo "Delta reconstruction mismatch." >&2; exit 4; }
      delta_sha="$(sha256sum "$delta_file" | awk '{print $1}')"; delta_size="$(stat -c '%s' "$delta_file")"
      delta_descriptor="$(jq -cn --arg from "$old_version" --arg key "$delta_key" --arg sha "$delta_sha" --argjson size "$delta_size" '[{from_version:$from,format:"xdelta3-vcdiff",key:$key,sha256:$sha,size_bytes:$size}]')"
    fi
  fi
fi
for i in 0 1 2; do
  put_immutable "${endpoints[$i]}" "${buckets[$i]}" "$bundle_key" "$bundle"
  put_immutable "${endpoints[$i]}" "${buckets[$i]}" "$manifest_key" "$manifest"
  put_immutable "${endpoints[$i]}" "${buckets[$i]}" "$sums_key" "$sums"
  if [[ -n "$delta_file" ]]; then put_immutable "${endpoints[$i]}" "${buckets[$i]}" "$delta_key" "$delta_file"; fi
done
mirrors="$(jq -cn --arg b1 "${bases[0]}" --arg b2 "${bases[1]}" --arg b3 "${bases[2]}" '[{id:"primary",download_base:$b1},{id:"replica-2",download_base:$b2},{id:"replica-3",download_base:$b3}]')"
feed="$work/feed.json"
jq -n --arg project "$PROJECT" --arg channel "$CHANNEL" --arg version "$VERSION" --arg repository "$SOURCE_REPOSITORY" --arg ref "$SOURCE_REF" --arg commit "$SOURCE_SHA" --arg registry "$REGISTRY_REF" --arg digest "$REGISTRY_DIGEST" --arg signature "$REGISTRY_REF@$REGISTRY_DIGEST" --arg bundle_key "$bundle_key" --arg manifest_key "$manifest_key" --arg checksums_key "$sums_key" --arg bundle_sha "$bundle_sha" --argjson bundle_size "$bundle_size" --argjson mirrors "$mirrors" --argjson deltas "$delta_descriptor" '{
 schema:"ivan-vhs.delivery-channel-feed.v1",project:$project,channel:$channel,version:$version,
 source:{repository:$repository,ref:$ref,commit:$commit},
 registry:{reference:$registry,digest:$digest,signature:$signature},
 artifact:{bundle_key:$bundle_key,sha256:$bundle_sha,size_bytes:$bundle_size,manifest_key:$manifest_key,checksums_key:$checksums_key},
 mirrors:$mirrors,deltas:$deltas
}' > "$feed"
version_feed_key="feeds/$PROJECT/$CHANNEL/$VERSION.json"; latest_key="feeds/$PROJECT/$CHANNEL/latest.json"
for i in 0 1 2; do put_immutable "${endpoints[$i]}" "${buckets[$i]}" "$version_feed_key" "$feed"; done
for i in 0 1 2; do
  endpoint="${endpoints[$i]}"; bucket="${buckets[$i]}"
  if [[ -s "$old_feed" ]]; then aws --endpoint-url "$endpoint" s3 cp "$old_feed" "s3://$bucket/feeds/$PROJECT/$CHANNEL/previous.json" --only-show-errors; fi
  aws --endpoint-url "$endpoint" s3 cp "$feed" "s3://$bucket/$latest_key" --only-show-errors
  verify="$work/latest-$i.json"; aws --endpoint-url "$endpoint" s3 cp "s3://$bucket/$latest_key" "$verify" --only-show-errors
  cmp -s "$feed" "$verify" || { echo "Feed pointer verification failed on replica $((i+1))." >&2; exit 5; }
done
echo "Published $PROJECT/$CHANNEL/$VERSION on three replicas. Bundle SHA-256: $bundle_sha"
if [[ -n "$delta_file" ]]; then echo "VCDIFF delta generated and reconstructed successfully."; else echo "No verified prior bundle; full bundle remains available."; fi
