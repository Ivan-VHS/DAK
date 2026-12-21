#!/usr/bin/env bash
set -euo pipefail
umask 077
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

python3 scripts/check-config.py
command -v docker >/dev/null 2>&1 || { echo "docker is required" >&2; exit 2; }
docker compose version >/dev/null

mkdir -p state/postgres state/forgejo state/caddy/data state/caddy/config
chmod 700 state state/postgres state/forgejo state/caddy state/caddy/data state/caddy/config

# The Forgejo rootless image runs as UID/GID 1000 inside the container.
chown -R 1000:1000 state/forgejo

docker compose --env-file .env config --quiet
docker compose --env-file .env up -d
