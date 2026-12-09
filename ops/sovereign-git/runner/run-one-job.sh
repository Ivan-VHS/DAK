#!/usr/bin/env bash
set -euo pipefail
set +x
: "${FORGEJO_RUNNER_CONFIG:?set FORGEJO_RUNNER_CONFIG to the private runner config path}"
[[ -f "$FORGEJO_RUNNER_CONFIG" ]] || { echo "runner config file not found" >&2; exit 2; }
if [[ "$(stat -c '%a' "$FORGEJO_RUNNER_CONFIG")" != "600" ]]; then
  echo "runner config must have mode 600" >&2
  exit 2
fi
command -v forgejo-runner >/dev/null 2>&1 || { echo "forgejo-runner binary is required" >&2; exit 2; }
exec forgejo-runner --config "$FORGEJO_RUNNER_CONFIG" one-job
