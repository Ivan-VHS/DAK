#!/usr/bin/env bash
set -euo pipefail
set +x
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
: "${FORGEJO_RUNNER_NAME:?set FORGEJO_RUNNER_NAME}"
: "${FORGEJO_RUNNER_SCOPE:?set the narrowest repository or organization scope}"
: "${FORGEJO_RUNNER_SECRET:?set the generated 40-character runner registration secret}"

if [[ ! "$FORGEJO_RUNNER_SECRET" =~ ^[0-9a-fA-F]{40}$ ]]; then
  echo "FORGEJO_RUNNER_SECRET must be exactly 40 hexadecimal characters" >&2
  exit 2
fi

printf '%s' "$FORGEJO_RUNNER_SECRET" | \
  docker compose --env-file .env exec -T forgejo forgejo forgejo-cli actions register \
    --name "$FORGEJO_RUNNER_NAME" \
    --scope "$FORGEJO_RUNNER_SCOPE" \
    --secret-stdin \
    --ephemeral
