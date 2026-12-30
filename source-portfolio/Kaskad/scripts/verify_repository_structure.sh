#!/usr/bin/env bash
set -euo pipefail
# Compatibility entry point; use scripts/verify-repository-structure.sh.
exec "$(dirname "${BASH_SOURCE[0]}")/verify-repository-structure.sh" "$@"
