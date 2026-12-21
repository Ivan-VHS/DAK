#!/usr/bin/env bash
set -euo pipefail
set +x
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
ENV_FILE="$ROOT/.env"
[[ -f "$ENV_FILE" ]] || { echo "missing .env" >&2; exit 2; }

while IFS= read -r line || [[ -n "$line" ]]; do
  [[ -z "$line" || "$line" == #* ]] && continue
  [[ "$line" == *=* ]] || { echo "invalid .env line" >&2; exit 2; }
  key="${line%%=*}"
  value="${line#*=}"
  case "$key" in
    FORGEJO_ADMIN_USER|FORGEJO_ADMIN_EMAIL|FORGEJO_ADMIN_PASSWORD) export "$key=$value" ;;
  esac
done < "$ENV_FILE"

: "${FORGEJO_ADMIN_USER:?missing FORGEJO_ADMIN_USER}"
: "${FORGEJO_ADMIN_EMAIL:?missing FORGEJO_ADMIN_EMAIL}"
: "${FORGEJO_ADMIN_PASSWORD:?missing FORGEJO_ADMIN_PASSWORD}"

docker compose --env-file .env exec -T forgejo forgejo admin user create \
  --admin \
  --username "$FORGEJO_ADMIN_USER" \
  --email "$FORGEJO_ADMIN_EMAIL" \
  --password "$FORGEJO_ADMIN_PASSWORD"
