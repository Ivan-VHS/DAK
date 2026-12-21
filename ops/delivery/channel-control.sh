#!/usr/bin/env bash
set -euo pipefail
[[ $# -eq 4 ]] || { echo "Usage: channel-control.sh <promote|rollback> <project> <channel> <version>" >&2; exit 2; }
operation="$1"; project="$2"; channel="$3"; version="$4"
[[ "$operation" == "promote" || "$operation" == "rollback" ]] || exit 2
[[ "$project" =~ ^[a-z][a-z0-9-]*$ && "$channel" =~ ^(nightly|beta|stable|research)$ && "$version" != *"/"* && "$version" != *" "* ]] || exit 2
for tool in aws jq sha256sum; do command -v "$tool" >/dev/null; done
work="$(mktemp -d)"; trap 'rm -rf "$work"' EXIT
endpoints=(); buckets=()
for n in 1 2 3; do ev="DAK_S3_ENDPOINT_$n"; bv="DAK_S3_BUCKET_$n"; e="${!ev:-}"; b="${!bv:-}"; [[ -n "$e" && -n "$b" && "$e" == https://* ]] || { echo "Three HTTPS replicas required." >&2; exit 2; }; endpoints+=("$e"); buckets+=("$b"); done
version_key="feeds/$project/$channel/$version.json"; latest_key="feeds/$project/$channel/latest.json"
feed="$work/target.json"; aws --endpoint-url "${endpoints[0]}" s3 cp "s3://${buckets[0]}/$version_key" "$feed" --only-show-errors
jq -e --arg p "$project" --arg c "$channel" --arg v "$version" '.schema=="ivan-vhs.delivery-channel-feed.v1" and .project==$p and .channel==$c and .version==$v' "$feed" >/dev/null
bundle_key="$(jq -r '.artifact.bundle_key' "$feed")"; expected="$(jq -r '.artifact.sha256' "$feed")"
[[ "$expected" =~ ^[0-9a-f]{64}$ ]] || { echo "Invalid target checksum." >&2; exit 3; }
for i in 0 1 2; do
  candidate="$work/target-$i.tar.gz"; aws --endpoint-url "${endpoints[$i]}" s3 cp "s3://${buckets[$i]}/$bundle_key" "$candidate" --only-show-errors
  [[ "$(sha256sum "$candidate" | awk '{print $1}')" == "$expected" ]] || { echo "Target release missing or corrupt on replica $((i+1))." >&2; exit 3; }
done
for i in 0 1 2; do
  e="${endpoints[$i]}"; b="${buckets[$i]}"; current="$work/current-$i.json"
  if aws --endpoint-url "$e" s3 cp "s3://$b/$latest_key" "$current" --only-show-errors 2>/dev/null; then aws --endpoint-url "$e" s3 cp "$current" "s3://$b/feeds/$project/$channel/previous.json" --only-show-errors; fi
  aws --endpoint-url "$e" s3 cp "$feed" "s3://$b/$latest_key" --only-show-errors
  check="$work/check-$i.json"; aws --endpoint-url "$e" s3 cp "s3://$b/$latest_key" "$check" --only-show-errors
  cmp -s "$feed" "$check" || { echo "Pointer verification failed on replica $((i+1))." >&2; exit 4; }
done
echo "$operation completed: $project/$channel now points to $version; full bundle hash was verified on all replicas."
