#!/usr/bin/env bash
set -euo pipefail

# Compatibility entrypoint for the legacy check context.
# Merge mutations are owned exclusively by Merge Conveyor.
bash -n .github/auto-merge-omega.sh
python3 .github/scripts/validate_orchestration_contract.py
