#!/usr/bin/env bash
set -euo pipefail
if ! git rev-parse --show-toplevel >/dev/null 2>&1; then
  echo "ERROR: run from inside a Git repository" >&2
  exit 2
fi
cd "$(git rev-parse --show-toplevel)"
warnings=0
warn() {
  warnings=$((warnings + 1))
  printf 'WARN: %s\n' "$1"
  printf '::warning title=Repository layout audit::%s\n' "$1"
}
for required in README.md REPOSITORY_ORDER.md mkdocs.yml requirements.txt .gitignore docs/REPOSITORY_STRUCTURE_PROFILE.md .github/workflows; do
  [ -e "$required" ] || warn "Missing documentation repository baseline: $required"
done
while IFS= read -r -d '' path; do
  case "$path" in
    */.venv/*|.venv|*/__pycache__/*|__pycache__|*/.pytest_cache/*|.pytest_cache|*/.mypy_cache/*|.mypy_cache)
      warn "Tracked generated environment/cache candidate: $path" ;;
    site/*|build/*|.cache/*|*/site/*|*/build/*|*/.cache/*)
      warn "Tracked documentation build output candidate: $path" ;;
    */misc/*|misc/*|*/temp/*|temp/*|*/tmp/*|tmp/*|*/backup/*|backup/*|*/old/*|old/*|*/final/*|final/*)
      warn "Ambiguous directory name requires review: $path" ;;
  esac
done < <(git ls-files -z)
tracked=$(git ls-files | wc -l | tr -d ' ')
printf 'INFO: tracked files: %s\n' "$tracked"
printf 'INFO: audit is advisory and read-only; no changes made.\n'
printf 'SUMMARY: %s warning(s).\n' "$warnings"
exit 0
