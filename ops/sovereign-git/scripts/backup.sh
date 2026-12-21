#!/usr/bin/env bash
set -euo pipefail
umask 077
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
ENV_FILE="$ROOT/.env"
[[ -f "$ENV_FILE" ]] || { echo "missing .env" >&2; exit 2; }
[[ $# -eq 1 ]] || { echo "usage: $0 BACKUP_DIRECTORY" >&2; exit 2; }

POSTGRES_DB=""
POSTGRES_USER=""
while IFS= read -r line || [[ -n "$line" ]]; do
  [[ -z "$line" || "$line" == #* ]] && continue
  [[ "$line" == *=* ]] || { echo "invalid .env line" >&2; exit 2; }
  key="${line%%=*}"
  value="${line#*=}"
  case "$key" in POSTGRES_DB|POSTGRES_USER) printf -v "$key" '%s' "$value" ;; esac
done < "$ENV_FILE"
: "${POSTGRES_DB:?missing POSTGRES_DB}"
: "${POSTGRES_USER:?missing POSTGRES_USER}"

BACKUP_DIR="$(mkdir -p -- "$1" && cd -- "$1" && pwd)"
STATE_DIR="$(cd -- "$ROOT/state" && pwd)"
case "$BACKUP_DIR/" in "$STATE_DIR/"*) echo "backup directory must be outside state/" >&2; exit 2 ;; esac
chmod 700 "$BACKUP_DIR"
[[ ! -e "$BACKUP_DIR/forgejo-db.dump" && ! -e "$BACKUP_DIR/forgejo-data.tar.gz" ]] || {
  echo "backup files already exist; refusing to overwrite" >&2; exit 2;
}

COMPOSE=(docker compose --env-file "$ENV_FILE" -f "$ROOT/compose.yaml")
app_stopped=0
restart_app() {
  if [[ "$app_stopped" -eq 1 ]]; then
    "${COMPOSE[@]}" start caddy forgejo >/dev/null || true
  fi
}
trap restart_app EXIT

"${COMPOSE[@]}" stop forgejo caddy
app_stopped=1
"${COMPOSE[@]}" exec -T db pg_dump -U "$POSTGRES_USER" -d "$POSTGRES_DB" -Fc > "$BACKUP_DIR/forgejo-db.dump"
tar --numeric-owner -czf "$BACKUP_DIR/forgejo-data.tar.gz" -C "$ROOT/state" forgejo caddy
{
  printf 'format=ivhs-forgejo-backup-v2\n'
  printf 'repository=Ivan-VHS/DAK\n'
  printf 'created_utc=%s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
} > "$BACKUP_DIR/backup-info.txt"
(
  cd "$BACKUP_DIR"
  sha256sum forgejo-db.dump forgejo-data.tar.gz backup-info.txt > SHA256SUMS
)
chmod 600 "$BACKUP_DIR"/*
"${COMPOSE[@]}" start caddy forgejo
app_stopped=0
trap - EXIT
printf 'backup created: %s\n' "$BACKUP_DIR"
