#!/usr/bin/env bash
set -euo pipefail
umask 077
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
ENV_FILE="$ROOT/.env"
[[ -f "$ENV_FILE" ]] || { echo "missing .env" >&2; exit 2; }
[[ $# -eq 2 && "$2" == "--confirm-overwrite" ]] || {
  echo "usage: $0 BACKUP_DIRECTORY --confirm-overwrite" >&2
  exit 2
}

python3 scripts/check-config.py
BACKUP_DIR="$(cd -- "$1" && pwd)"
for file in SHA256SUMS forgejo-db.dump forgejo-data.tar.gz backup-info.txt; do
  [[ -f "$BACKUP_DIR/$file" ]] || { echo "backup is incomplete: $file" >&2; exit 2; }
done
(
  cd "$BACKUP_DIR"
  sha256sum --check SHA256SUMS
)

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

python3 - "$BACKUP_DIR/forgejo-data.tar.gz" <<'PY'
import pathlib
import sys
import tarfile
archive_path = pathlib.Path(sys.argv[1])
with tarfile.open(archive_path, "r:gz") as archive:
    members = archive.getmembers()
    if not members:
        raise SystemExit("empty Forgejo data archive")
    for member in members:
        path = pathlib.PurePosixPath(member.name)
        if path.is_absolute() or ".." in path.parts or not path.parts or path.parts[0] != "forgejo":
            raise SystemExit("unsafe path in Forgejo data archive")
PY

STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
SAFETY_DIR="$BACKUP_DIR.pre-restore-$STAMP"
bash "$ROOT/scripts/backup.sh" "$SAFETY_DIR"

COMPOSE=(docker compose --env-file "$ENV_FILE" -f "$ROOT/compose.yaml")
"${COMPOSE[@]}" stop forgejo

RESTORE_TMP=""
app_stopped=1
cleanup() {
  if [[ -n "$RESTORE_TMP" && -d "$RESTORE_TMP" ]]; then
    rm -rf -- "$RESTORE_TMP"
  fi
  if [[ "$app_stopped" -eq 1 ]]; then
    "${COMPOSE[@]}" start forgejo >/dev/null || true
  fi
}
trap cleanup EXIT
RESTORE_TMP="$(mktemp -d "$ROOT/state/restore.XXXXXX")"
tar -xzf "$BACKUP_DIR/forgejo-data.tar.gz" -C "$RESTORE_TMP"
[[ -d "$RESTORE_TMP/forgejo" ]] || { echo "archive does not contain forgejo data directory" >&2; exit 2; }

"${COMPOSE[@]}" exec -T db dropdb --if-exists -U "$POSTGRES_USER" "$POSTGRES_DB"
"${COMPOSE[@]}" exec -T db createdb -U "$POSTGRES_USER" -O "$POSTGRES_USER" "$POSTGRES_DB"
"${COMPOSE[@]}" exec -T db pg_restore --exit-on-error --no-owner --no-privileges -U "$POSTGRES_USER" -d "$POSTGRES_DB" < "$BACKUP_DIR/forgejo-db.dump"

if [[ -e "$ROOT/state/forgejo" ]]; then
  mv "$ROOT/state/forgejo" "$ROOT/state/forgejo.pre-restore.$STAMP"
fi
mv "$RESTORE_TMP/forgejo" "$ROOT/state/forgejo"
chown -R 1000:1000 "$ROOT/state/forgejo"
"${COMPOSE[@]}" start forgejo
app_stopped=0
trap - EXIT
cleanup
printf 'restore completed from %s; safety backup: %s\n' "$BACKUP_DIR" "$SAFETY_DIR"
