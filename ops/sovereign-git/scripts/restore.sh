#!/usr/bin/env bash
set -euo pipefail
umask 077
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
ENV_FILE="$ROOT/.env"
[[ -f "$ENV_FILE" ]] || { echo "missing .env" >&2; exit 2; }
[[ $# -eq 2 && "$2" == "--confirm-overwrite" ]] || {
  echo "usage: bash scripts/restore.sh BACKUP_DIRECTORY --confirm-overwrite" >&2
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
grep -qx 'format=ivhs-forgejo-backup-v2' "$BACKUP_DIR/backup-info.txt" || {
  echo "unsupported backup format" >&2
  exit 2
}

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
expected_roots = {"forgejo", "caddy"}
seen_roots = set()

with tarfile.open(archive_path, "r:gz") as archive:
    members = archive.getmembers()
    if not members:
        raise SystemExit("empty Forgejo data archive")

    for member in members:
        path = pathlib.PurePosixPath(member.name)
        if path.is_absolute() or ".." in path.parts or not path.parts:
            raise SystemExit("unsafe path in Forgejo data archive")
        if path.parts[0] not in expected_roots:
            raise SystemExit("unexpected top-level path in Forgejo data archive")
        if member.issym() or member.islnk() or not (member.isfile() or member.isdir()):
            raise SystemExit("links and special files are not allowed in Forgejo data archive")
        seen_roots.add(path.parts[0])

missing = sorted(expected_roots - seen_roots)
if missing:
    raise SystemExit("backup is missing required state trees: " + ", ".join(missing))
PY

STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
SAFETY_DIR="$BACKUP_DIR.pre-restore-$STAMP"
bash "$ROOT/scripts/backup.sh" "$SAFETY_DIR"

COMPOSE=(docker compose --env-file "$ENV_FILE" -f "$ROOT/compose.yaml")
"${COMPOSE[@]}" stop forgejo caddy

RESTORE_TMP=""
app_stopped=1
restore_started=1
forgejo_saved=0
caddy_saved=0
cleanup() {
  local original_status=$?
  trap - EXIT
  set +e

  if [[ "$original_status" -ne 0 && "$restore_started" -eq 1 ]]; then
    # Revert the database from the safety snapshot before bringing the old app
    # state back online. Errors here are reported through the original failure.
    "${COMPOSE[@]}" exec -T db dropdb --if-exists -U "$POSTGRES_USER" "$POSTGRES_DB" >/dev/null 2>&1
    "${COMPOSE[@]}" exec -T db createdb -U "$POSTGRES_USER" -O "$POSTGRES_USER" "$POSTGRES_DB" >/dev/null 2>&1
    "${COMPOSE[@]}" exec -T db pg_restore --exit-on-error --no-owner --no-privileges -U "$POSTGRES_USER" -d "$POSTGRES_DB" < "$SAFETY_DIR/forgejo-db.dump" >/dev/null 2>&1

    if [[ "$forgejo_saved" -eq 1 && -d "$ROOT/state/forgejo.pre-restore.$STAMP" ]]; then
      rm -rf -- "$ROOT/state/forgejo"
      mv "$ROOT/state/forgejo.pre-restore.$STAMP" "$ROOT/state/forgejo"
    fi
    if [[ "$caddy_saved" -eq 1 && -d "$ROOT/state/caddy.pre-restore.$STAMP" ]]; then
      rm -rf -- "$ROOT/state/caddy"
      mv "$ROOT/state/caddy.pre-restore.$STAMP" "$ROOT/state/caddy"
    fi
  fi

  if [[ -n "$RESTORE_TMP" && -d "$RESTORE_TMP" ]]; then
    rm -rf -- "$RESTORE_TMP"
  fi
  if [[ "$app_stopped" -eq 1 ]]; then
    "${COMPOSE[@]}" start caddy forgejo >/dev/null
  fi
  exit "$original_status"
}
trap cleanup EXIT

RESTORE_TMP="$(mktemp -d "$ROOT/state/restore.XXXXXX")"
tar -xzf "$BACKUP_DIR/forgejo-data.tar.gz" -C "$RESTORE_TMP"
[[ -d "$RESTORE_TMP/forgejo" && -d "$RESTORE_TMP/caddy" ]] || {
  echo "archive is missing Forgejo or Caddy state" >&2
  exit 2
}

"${COMPOSE[@]}" exec -T db dropdb --if-exists -U "$POSTGRES_USER" "$POSTGRES_DB"
"${COMPOSE[@]}" exec -T db createdb -U "$POSTGRES_USER" -O "$POSTGRES_USER" "$POSTGRES_DB"
"${COMPOSE[@]}" exec -T db pg_restore --exit-on-error --no-owner --no-privileges -U "$POSTGRES_USER" -d "$POSTGRES_DB" < "$BACKUP_DIR/forgejo-db.dump"

if [[ -e "$ROOT/state/forgejo" ]]; then
  mv "$ROOT/state/forgejo" "$ROOT/state/forgejo.pre-restore.$STAMP"
  forgejo_saved=1
fi
if [[ -e "$ROOT/state/caddy" ]]; then
  mv "$ROOT/state/caddy" "$ROOT/state/caddy.pre-restore.$STAMP"
  caddy_saved=1
fi
mv "$RESTORE_TMP/forgejo" "$ROOT/state/forgejo"
mv "$RESTORE_TMP/caddy" "$ROOT/state/caddy"
chown -R 1000:1000 "$ROOT/state/forgejo"

"${COMPOSE[@]}" start caddy forgejo
restore_started=0
app_stopped=0
trap - EXIT
rm -rf -- "$RESTORE_TMP"
printf 'restore completed from %s; safety backup: %s\n' "$BACKUP_DIR" "$SAFETY_DIR"
