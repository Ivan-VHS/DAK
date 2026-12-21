#!/usr/bin/env bash
set -euo pipefail
umask 077

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="$ROOT/.env"
[[ -f "$ENV_FILE" ]] || { echo "missing .env; configure the Forgejo host first" >&2; exit 2; }

FORGEJO_DOMAIN=""
FORGEJO_SSH_PORT="2222"
while IFS= read -r line || [[ -n "$line" ]]; do
  [[ -z "$line" || "$line" == \#* ]] && continue
  [[ "$line" == *=* ]] || { echo "invalid .env line" >&2; exit 2; }
  key="${line%%=*}"
  value="${line#*=}"
  case "$key" in
    FORGEJO_DOMAIN) FORGEJO_DOMAIN="$value" ;;
    FORGEJO_SSH_PORT) FORGEJO_SSH_PORT="$value" ;;
  esac
done < "$ENV_FILE"

: "${FORGEJO_DOMAIN:?missing FORGEJO_DOMAIN in .env}"
: "${IVHS_CHECKOUT_MIRROR_URL:?set IVHS_CHECKOUT_MIRROR_URL to the internal actions/checkout SSH URL}"

EXPECTED_URL="ssh://git@${FORGEJO_DOMAIN}:${FORGEJO_SSH_PORT}/actions/checkout.git"
[[ "$IVHS_CHECKOUT_MIRROR_URL" == "$EXPECTED_URL" ]] || {
  echo "destination must exactly match the configured Forgejo host and actions/checkout path" >&2
  exit 2
}

APPLY=0
CONFIRM=""
while (($#)); do
  case "$1" in
    --apply) APPLY=1 ;;
    --confirm-action)
      shift
      (($#)) || { echo "--confirm-action requires actions/checkout" >&2; exit 2; }
      CONFIRM="$1"
      ;;
    *)
      echo "usage: IVHS_CHECKOUT_MIRROR_URL=ssh://git@HOST:PORT/actions/checkout.git bash $0 [--apply --confirm-action actions/checkout]" >&2
      exit 2
      ;;
  esac
  shift
done
if [[ "$APPLY" -eq 1 && "$CONFIRM" != "actions/checkout" ]]; then
  echo "write requires --confirm-action actions/checkout" >&2
  exit 2
fi

EXPECTED_COMMIT="11bd71901bbe5b1630ceea73d27597364c9af683"
TMP_DIR="$(mktemp -d)"
cleanup() { rm -rf -- "$TMP_DIR"; }
trap cleanup EXIT

git clone --mirror https://github.com/actions/checkout.git "$TMP_DIR/checkout.git"
git -C "$TMP_DIR/checkout.git" cat-file -e "${EXPECTED_COMMIT}^{commit}" || {
  echo "the pinned checkout commit is absent from the upstream mirror clone" >&2
  exit 2
}

PUSH_ARGS=(--all)
TAG_ARGS=(--tags)
if [[ "$APPLY" -eq 0 ]]; then
  PUSH_ARGS+=(--dry-run)
  TAG_ARGS+=(--dry-run)
fi

git -C "$TMP_DIR/checkout.git" push "$IVHS_CHECKOUT_MIRROR_URL" "${PUSH_ARGS[@]}"
git -C "$TMP_DIR/checkout.git" push "$IVHS_CHECKOUT_MIRROR_URL" "${TAG_ARGS[@]}"

if [[ "$APPLY" -eq 1 ]]; then
  VERIFY_DIR="$TMP_DIR/verify.git"
  git clone --mirror "$IVHS_CHECKOUT_MIRROR_URL" "$VERIFY_DIR"
  git -C "$VERIFY_DIR" cat-file -e "${EXPECTED_COMMIT}^{commit}" || {
    echo "the pinned checkout commit is not reachable on the internal mirror" >&2
    exit 2
  }
  echo "actions/checkout mirror updated and pinned commit verified"
else
  echo "dry-run complete; no destination refs were changed"
  echo "apply with: --apply --confirm-action actions/checkout"
fi
